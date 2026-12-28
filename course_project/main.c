#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <locale.h>
#include "kp.h"

int main() {
    float hdd[MAX_POINTS];
    float ssd[MAX_POINTS];
    float app[MAX_POINTS];
    int has_hdd[MAX_POINTS];
    int has_ssd[MAX_POINTS];
    int has_app[MAX_POINTS];

    float q_hdd[MAX_POINTS];
    float q_ssd[MAX_POINTS];
    float q_app[MAX_POINTS];
    int err_flag[MAX_POINTS];
    Incident incidents[MAX_POINTS];
    FileInfo file_info;

    int n = 0;
    int k = 2;
    float l_crit = 1.5f;
    int brief_mode = 0;
    int choice = -1;
    int inc_count = 0;
    int i;

    setlocale(LC_ALL, "");
    setlocale(LC_NUMERIC, "C");

    printf("Контроль облачной инфраструктуры\n");

    if (!read_telemetry_file("telemetry.txt", hdd, ssd, app, has_hdd, has_ssd, has_app, MAX_POINTS, &n, &file_info)) {
        printf("Ошибка чтения telemetry.txt\n");
        return 1;
    }

    while (choice != 0) {
        printf("\n1 - Полный отчёт\n");
        printf("2 - Только инциденты\n");
        printf("3 - Статистика\n");
        printf("4 - Настроить k и L\n");
        printf("5 - Переключить краткий/полный вывод\n");
        printf("0 - Выход\n");
        printf("Выбор: ");

        if (scanf("%d", &choice) != 1) {
            printf("Ошибка ввода пункта меню.\n");
            return 1;
        }

        if (choice == 1 || choice == 2) {
            inc_count = 0;
            for (i = 0; i < n; i++) {
                int ok_h, ok_s, ok_a;
                int st_h, st_s, st_a;

                q_hdd[i] = 0.0f;
                q_ssd[i] = 0.0f;
                q_app[i] = 0.0f;
                err_flag[i] = 0;

                if (i < k || !has_hdd[i] || !has_ssd[i] || !has_app[i] || !has_hdd[i - k] || !has_ssd[i - k] || !has_app[i - k]) {
                    err_flag[i] = (i >= k) ? 1 : 0;
                    if (choice == 1 && !brief_mode) {
                        printf("t=%d: нет данных для сравнения\n", i + 1);
                    }
                    continue;
                }

                ok_h = calc_q(hdd[i], hdd[i - k], &q_hdd[i]);
                ok_s = calc_q(ssd[i], ssd[i - k], &q_ssd[i]);
                ok_a = calc_q(app[i], app[i - k], &q_app[i]);

                if (!ok_h || !ok_s || !ok_a) {
                    err_flag[i] = 1;
                    if (choice == 1) {
                        printf("t=%d: ошибка деления на 0\n", i + 1);
                    }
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

                if (choice == 1) {
                    printf("t=%d: Q=(%+.3f, %+.3f, %+.3f) X=(%.1f, %.1f, %.1f)\n", i + 1, q_hdd[i], q_ssd[i], q_app[i], hdd[i], ssd[i], app[i]);
                }
            }

            printf("Инцидентов: %d\n", inc_count);
            for (i = 0; i < inc_count; i++) {
                printf("  t=%d, type=%d\n", incidents[i].time, incidents[i].type);
            }
        }
        else if (choice == 3) {
            printf("HDD: mean=%.2f min=%.2f max=%.2f\n", calc_mean(hdd, n), calc_min(hdd, n), calc_max(hdd, n));
            printf("SSD: mean=%.2f min=%.2f max=%.2f\n", calc_mean(ssd, n), calc_min(ssd, n), calc_max(ssd, n));
            printf("APP: mean=%.2f min=%.2f max=%.2f\n", calc_mean(app, n), calc_min(app, n), calc_max(app, n));
        }
        else if (choice == 4) {
            printf("Введите k (>= 1) и L (> 0): ");
            if (scanf("%d %f", &k, &l_crit) != 2 || k < 1 || l_crit <= 0.0f) {
                int ch;
                while ((ch = getchar()) != EOF && ch != '\n') {
                }
                k = 2;
                l_crit = 1.5f;
                printf("Некорректный ввод, заданы k=2, L=1.5\n");
            }
        }
        else if (choice == 5) {
            brief_mode = !brief_mode;
        }
    }

    (void)file_info;
    return 0;
}
