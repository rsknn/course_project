#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <locale.h>

#define MAX_POINTS 128

typedef struct {
    int time;
    int type;
} Incident;

/* Прототипы функций */
int read_telemetry_file(const char *filename, float hdd[], float ssd[], float app[], int max_n, int *out_n);
int calc_q(float x_cur, float x_prev, float *out_q);
int evaluate_state(float q, float l_crit);
int check_incident(int st_hdd, int st_ssd, int st_app);
void print_results(int n, int k, float l_crit, int brief_mode, float hdd[], float ssd[], float app[], float q_hdd[], float q_ssd[], float q_app[], int err_flag[], Incident incidents[], int inc_count);

int main(void) {
    float hdd[MAX_POINTS];
    float ssd[MAX_POINTS];
    float app[MAX_POINTS];
    float q_hdd[MAX_POINTS];
    float q_ssd[MAX_POINTS];
    float q_app[MAX_POINTS];
    int err_flag[MAX_POINTS];
    Incident incidents[MAX_POINTS];

    int n = 0;
    int k = 2;
    float l_crit = 1.5f;
    int brief_mode = 0;
    int choice = -1;
    int inc_count = 0;
    int i;

    setlocale(LC_ALL, "");
    setlocale(LC_NUMERIC, "C");

    printf("Программа контроля облачной инфраструктуры\n");

    if (!read_telemetry_file("telemetry.txt", hdd, ssd, app, MAX_POINTS, &n) || n <= 0) {
        printf("Ошибка чтения telemetry.txt\n");
        return 1;
    }

    while (choice != 0) {
        printf("\nМеню КТ2\n");
        printf("1. Задать k (сейчас %d)\n", k);
        printf("2. Задать L (сейчас %.2f)\n", l_crit);
        printf("3. Режим вывода (сейчас %s)\n", brief_mode ? "краткий" : "полный");
        printf("4. Расчёт и контроль\n");
        printf("0. Выход\n");
        printf("Выбор: ");

        if (scanf("%d", &choice) != 1) {
            printf("Ошибка ввода пункта меню.\n");
            return 1;
        }

        if (choice == 1) {
            printf("Введите k (>= 1): ");
            if (scanf("%d", &k) != 1 || k < 1) {
                printf("Некорректное k, оставлено 2.\n");
                k = 2;
            }
        } else if (choice == 2) {
            printf("Введите L (> 0): ");
            if (scanf("%f", &l_crit) != 1 || l_crit <= 0.0f) {
                printf("Некорректное L, оставлено 1.5.\n");
                l_crit = 1.5f;
            }
        } else if (choice == 3) {
            brief_mode = !brief_mode;
        } else if (choice == 4) {
            inc_count = 0;

            for (i = 0; i < n; i++) {
                int ok_h, ok_s, ok_a;
                int st_h, st_s, st_a;

                q_hdd[i] = 0.0f;
                q_ssd[i] = 0.0f;
                q_app[i] = 0.0f;
                err_flag[i] = 0;

                if (i < k) {
                    continue;
                }

                ok_h = calc_q(hdd[i], hdd[i - k], &q_hdd[i]);
                ok_s = calc_q(ssd[i], ssd[i - k], &q_ssd[i]);
                ok_a = calc_q(app[i], app[i - k], &q_app[i]);

                if (!ok_h || !ok_s || !ok_a) {
                    err_flag[i] = 1;
                    continue;
                }

                st_h = evaluate_state(q_hdd[i], l_crit);
                st_s = evaluate_state(q_ssd[i], l_crit);
                st_a = evaluate_state(q_app[i], l_crit);

                if (check_incident(st_h, st_s, st_a)) {
                    incidents[inc_count].time = i + 1;
                    incidents[inc_count].type = 1;
                    inc_count++;
                }
            }

            print_results(n, k, l_crit, brief_mode, hdd, ssd, app, q_hdd, q_ssd, q_app, err_flag, incidents, inc_count);
        }
    }

    return 0;
}

/* Чтение данных из файла. Возвращает 1 при успехе, 0 при ошибке. */
int read_telemetry_file(const char *filename, float hdd[], float ssd[], float app[], int max_n, int *out_n) {
    FILE *fp = fopen(filename, "r");
    int count = 0;

    if (fp == NULL || out_n == NULL) {
        return 0;
    }

    while (count < max_n && fscanf(fp, "%f %f %f", &hdd[count], &ssd[count], &app[count]) == 3) {
        count++;
    }

    fclose(fp);
    *out_n = count;
    return (count > 0);
}

/* Расчёт Q = (x_cur - x_prev) / x_prev. Возвращает 1 при успехе, 0 при делении на 0. */
int calc_q(float x_cur, float x_prev, float *out_q) {
    if (x_prev == 0.0f || out_q == NULL) {
        return 0;
    }
    *out_q = (x_cur - x_prev) / x_prev;
    return 1;
}

/* Контроль компонента: -1 СНИЖЕНИЕ, 0 НОРМА, 1 РОСТ. */
int evaluate_state(float q, float l_crit) {
    if (q < -l_crit) {
        return -1;
    }
    if (q > l_crit) {
        return 1;
    }
    return 0;
}

/* Правило «два из трёх»: 1 если инцидент есть, 0 если нет. */
int check_incident(int st_hdd, int st_ssd, int st_app) {
    int bad = 0;
    if (st_hdd != 0) bad++;
    if (st_ssd != 0) bad++;
    if (st_app != 0) bad++;
    return (bad >= 2) ? 1 : 0;
}

/* Вывод результатов расчёта и списка инцидентов. */
void print_results(int n, int k, float l_crit, int brief_mode, float hdd[], float ssd[], float app[], float q_hdd[], float q_ssd[], float q_app[], int err_flag[], Incident incidents[], int inc_count) {
    int i;

    printf("\nРезультаты (k=%d, L=%.2f):\n", k, l_crit);
    for (i = 0; i < n; i++) {
        if (i < k) {
            if (!brief_mode) {
                printf("t=%d: пропущено\n", i + 1);
            }
            continue;
        }
        if (err_flag[i]) {
            printf("t=%d: ошибка (деление на 0)\n", i + 1);
            continue;
        }
        printf("t=%d: Q=(%+.3f, %+.3f, %+.3f) X=(%.1f, %.1f, %.1f)\n",
               i + 1, q_hdd[i], q_ssd[i], q_app[i], hdd[i], ssd[i], app[i]);
    }

    printf("Инцидентов: %d\n", inc_count);
    for (i = 0; i < inc_count; i++) {
        printf("  t=%d, type=%d\n", incidents[i].time, incidents[i].type);
    }
}
