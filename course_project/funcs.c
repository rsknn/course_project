#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <string.h>
#include "kp.h"

int read_telemetry_file(const char* filename, float hdd[], float ssd[], float app[], int has_hdd[], int has_ssd[], int has_app[], int max_n, int* out_n, FileInfo* info) {
    FILE* fp;
    float val;
    int t_step;
    char comp[32];
    int idx;
    int max_t;
    int any_records;
    int i;
    int res;
    int ch;

    if (info != NULL) {
        memset(info, 0, sizeof(*info));
    }
    if (out_n != NULL) {
        *out_n = 0;
    }
    if (filename == NULL || hdd == NULL || ssd == NULL || app == NULL || has_hdd == NULL || has_ssd == NULL || has_app == NULL || max_n <= 0) {
        return 0;
    }

    for (i = 0; i < max_n; i++) {
        hdd[i] = 0.0f;
        ssd[i] = 0.0f;
        app[i] = 0.0f;
        has_hdd[i] = 0;
        has_ssd[i] = 0;
        has_app[i] = 0;
    }

    fp = fopen(filename, "r");
    if (fp == NULL) {
        return 0;
    }

    max_t = 0;
    any_records = 0;

    while ((res = fscanf(fp, " %f ; %d ; %31[^;\r\n]", &val, &t_step, comp)) != EOF) {
        if (res != 3) {
            if (info != NULL) {
                info->bad_records++;
            }
            while ((ch = fgetc(fp)) != EOF && ch != ';' && ch != '\n') {
            }
            continue;
        }

        /* Пропускаем разделитель ';' после кода компонента, если в строке несколько записей */
        ch = fgetc(fp);
        if (ch != EOF && ch != ';' && ch != '\n' && ch != '\r') {
            ungetc(ch, fp);
        }

        if (t_step <= 0) {
            if (info != NULL) {
                info->bad_records++;
            }
            continue;
        }

        if (t_step > max_n) {
            if (info != NULL) {
                info->overflow_count++;
            }
            continue;
        }

        idx = t_step - 1;
        if (strcmp(comp, "HDD") == 0) {
            hdd[idx] = val;
            has_hdd[idx] = 1;
        }
        else if (strcmp(comp, "SSD") == 0) {
            ssd[idx] = val;
            has_ssd[idx] = 1;
        }
        else if (strcmp(comp, "APP") == 0) {
            app[idx] = val;
            has_app[idx] = 1;
        }
        else {
            if (info != NULL) {
                info->unknown_comp++;
            }
            continue;
        }

        if (t_step > max_t) {
            max_t = t_step;
        }
        any_records = 1;
    }

    if (ferror(fp)) {
        fclose(fp);
        return 0;
    }

    if (fclose(fp) != 0) {
        return 0;
    }

    if (any_records == 0 || max_t <= 0) {
        if (out_n != NULL) {
            *out_n = 0;
        }
        return 0;
    }

    if (info != NULL) {
        info->read_ok = 1;
        info->max_t = max_t;
    }
    if (out_n != NULL) {
        *out_n = max_t;
    }
    return 1;
}

/* Расчёт Q = (x_cur - x_prev) / x_prev. Возвращает 1 при успехе, 0 при ошибке. */
int calc_q(float x_cur, float x_prev, float* out_q) {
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

/* Правило «два из трёх»: 1 если минимум два узла вне НОРМА, иначе 0. */
int check_incident(int st_hdd, int st_ssd, int st_app) {
    int bad = 0;
    if (st_hdd != 0) {
        bad++;
    }
    if (st_ssd != 0) {
        bad++;
    }
    if (st_app != 0) {
        bad++;
    }
    if (bad >= 2) {
        return 1;
    }
    return 0;
}

float calc_mean(float arr[], int n) {
    int i;
    float sum = 0.0f;
    if (n <= 0) {
        return 0.0f;
    }
    for (i = 0; i < n; i++) {
        sum += arr[i];
    }
    return sum / (float)n;
}

float calc_min(float arr[], int n) {
    int i;
    float m;
    if (n <= 0) {
        return 0.0f;
    }
    m = arr[0];
    for (i = 1; i < n; i++) {
        if (arr[i] < m) {
            m = arr[i];
        }
    }
    return m;
}

float calc_max(float arr[], int n) {
    int i;
    float m;
    if (n <= 0) {
        return 0.0f;
    }
    m = arr[0];
    for (i = 1; i < n; i++) {
        if (arr[i] > m) {
            m = arr[i];
        }
    }
    return m;
}
