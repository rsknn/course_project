#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <locale.h>

typedef struct {
    int time;
    int type;
} Incident;

/*
 * Функция: read_telemetry
 * Назначение: последовательное чтение одного отсчёта телеметрии с клавиатуры.
 * Параметры:
 *   hdd, ssd, app — указатели для записи значений компонентов;
 *   step — порядковый номер отсчёта (1..5).
 * Возвращает: 1 при корректном вводе трёх чисел, 0 при ошибке ввода.
 */
int read_telemetry(float* hdd, float* ssd, float* app, int step) {
    int read_count;

    printf("Отсчёт %d — введите HDD SSD APP (через пробел): ", step);
    read_count = scanf("%f %f %f", hdd, ssd, app);

    return (read_count == 3);
}

/*
 * Функция: calc_q
 * Назначение: расчёт относительного изменения Q[i] = (X[i] - X[i-k]) / X[i-k].
 * Параметры:
 *   x_cur  — текущее значение X[i];
 *   x_prev — предыдущее значение X[i-k] (ограничение: x_prev != 0).
 * Возвращает: значение показателя Q (или 0.0f при делении на ноль).
 */
float calc_q(float x_cur, float x_prev) {
    if (x_prev == 0.0f) {
        return 0.0f;
    }
    return (x_cur - x_prev) / x_prev;
}

/*
 * Функция: evaluate_state
 * Назначение: определение состояния компонента по критерию L.
 * Параметры:
 *   q      — вычисленный производный показатель Q;
 *   l_crit — пороговое значение критерия L (1.5).
 * Возвращает: -1 («СНИЖЕНИЕ»), 0 («НОРМА»), 1 («РОСТ»).
 */
int evaluate_state(float q, float l_crit) {
    if (q < -l_crit) {
        return -1;
    }
    if (q > l_crit) {
        return 1;
    }
    return 0;
}

/*
 * Функция: check_incident
 * Назначение: проверка правила инцидента «Два из трёх».
 * Параметры:
 *   st_hdd, st_ssd, st_app — коды состояний трёх компонентов.
 * Возвращает: 1, если минимум два компонента не в «НОРМА», иначе 0.
 */
int check_incident(int st_hdd, int st_ssd, int st_app) {
    return ((st_hdd != 0) && (st_ssd != 0)) ||
        ((st_hdd != 0) && (st_app != 0)) ||
        ((st_ssd != 0) && (st_app != 0));
}

/*
 * Функция: state_to_str
 * Назначение: преобразование числового кода состояния в текстовую метку.
 * Параметры:
 *   state — код состояния (-1, 0 или 1).
 * Возвращает: строковое название состояния.
 */
const char* state_to_str(int state) {
    if (state == -1) {
        return "СНИЖЕНИЕ";
    }
    if (state == 1) {
        return "РОСТ";
    }
    return "НОРМА";
}

int main(void) {
    const int steps = 5;
    const int k = 2;
    const float l_crit = 1.5f;

    int t;
    int st_hdd;
    int st_ssd;
    int st_app;
    int is_incident;
    int incident_count;

    float hdd_cur;
    float ssd_cur;
    float app_cur;

    float hdd_prev1;
    float ssd_prev1;
    float app_prev1;

    float hdd_prev2;
    float ssd_prev2;
    float app_prev2;

    float q_hdd;
    float q_ssd;
    float q_app;

    Incident current_incident;

    setlocale(LC_ALL, "");
    setlocale(LC_NUMERIC, "C");

    incident_count = 0;
    hdd_prev1 = 0.0f;
    ssd_prev1 = 0.0f;
    app_prev1 = 0.0f;
    hdd_prev2 = 0.0f;
    ssd_prev2 = 0.0f;
    app_prev2 = 0.0f;

    printf("Реализация программы контроля облачной инфраструктуры\n");
    printf("Программа последовательно анализирует телеметрию компонентов HDD, SSD, APP\n");
    printf("и выявляет инциденты по правилу \"два из трёх\" (k = %d, L = %.1f).\n\n", k, l_crit);

    for (t = 1; t <= steps; t++) {
        if (!read_telemetry(&hdd_cur, &ssd_cur, &app_cur, t)) {
            printf("Ошибка: некорректный ввод данных на отсчёте %d.\n", t);
            return 1;
        }

        if (t <= k) {
            st_hdd = 0;
            st_ssd = 0;
            st_app = 0;
            is_incident = 0;

            printf("  -> Отсчёт %d: недостаточно данных для k = %d | Статусы: HDD=%s, SSD=%s, APP=%s | Инцидент: НЕТ\n",
                t, k,
                state_to_str(st_hdd),
                state_to_str(st_ssd),
                state_to_str(st_app));
        }
        else if (hdd_prev2 == 0.0f || ssd_prev2 == 0.0f || app_prev2 == 0.0f) {
            printf("  -> Отсчёт %d: ошибка — деление на ноль (X[t-%d] = 0), расчёт пропущен.\n", t, k);
        }
        else {
            q_hdd = calc_q(hdd_cur, hdd_prev2);
            q_ssd = calc_q(ssd_cur, ssd_prev2);
            q_app = calc_q(app_cur, app_prev2);

            st_hdd = evaluate_state(q_hdd, l_crit);
            st_ssd = evaluate_state(q_ssd, l_crit);
            st_app = evaluate_state(q_app, l_crit);

            is_incident = check_incident(st_hdd, st_ssd, st_app);

            current_incident.time = t;
            current_incident.type = is_incident;

            if (is_incident) {
                incident_count++;
            }

            printf("  -> Отсчёт %d: Q(HDD)=%+.3f (%s), Q(SSD)=%+.3f (%s), Q(APP)=%+.3f (%s) | Инцидент: %s\n",
                current_incident.time,
                q_hdd, state_to_str(st_hdd),
                q_ssd, state_to_str(st_ssd),
                q_app, state_to_str(st_app),
                current_incident.type ? "ДА (тип 1)" : "НЕТ");
        }

        hdd_prev2 = hdd_prev1;
        hdd_prev1 = hdd_cur;

        ssd_prev2 = ssd_prev1;
        ssd_prev1 = ssd_cur;

        app_prev2 = app_prev1;
        app_prev1 = app_cur;
    }

    printf("\nИтого обработано отсчётов: %d. Зафиксировано инцидентов: %d.\n", steps, incident_count);

    return 0;
}