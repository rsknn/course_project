#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <string.h>
#include "kp.h"

/* Чтение файла формата Б (значение;время;компонент) с раскладкой по рядам. */
int read_telemetry_file(const char* filename, float hdd[], float ssd[], float app[], int has_hdd[], int has_ssd[], int has_app[], int max_n, int* out_n, FileInfo* info) {
    FILE* fp;
    char line[1024];
    int i;
    int max_t = 0;
    int any_records = 0;

    if (filename == NULL || out_n == NULL || info == NULL) {
        return 0;
    }

    info->read_ok = 0;
    info->bad_records = 0;
    info->unknown_comp = 0;
    info->overflow_count = 0;
    info->max_t = 0;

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

    while (fgets(line, sizeof(line), fp) != NULL) {
        char* p = line;
        while (*p != '\0') {
            float val;
            int t_step;
            char comp[16];
            char* sep1;
            char* sep2;
            char* end_rec;
            size_t len_comp;

            while (*p == ';' || *p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') {
                p++;
            }
            if (*p == '\0') {
                break;
            }

            end_rec = strchr(p, '\n');
            if (end_rec != NULL) {
                *end_rec = '\0';
            }

            sep1 = strchr(p, ';');
            if (sep1 == NULL) {
                info->bad_records++;
                break;
            }
            *sep1 = '\0';

            sep2 = strchr(sep1 + 1, ';');
            if (sep2 == NULL) {
                info->bad_records++;
                break;
            }
            *sep2 = '\0';

            if (sscanf(p, "%f", &val) != 1 || sscanf(sep1 + 1, "%d", &t_step) != 1) {
                info->bad_records++;
                p = sep2 + 1;
                continue;
            }

            if (t_step < 1) {
                info->bad_records++;
                p = sep2 + 1;
                continue;
            }

            len_comp = strlen(sep2 + 1);
            while (len_comp > 0 && (sep2[1 + len_comp - 1] == ' ' || sep2[1 + len_comp - 1] == '\r')) {
                sep2[1 + len_comp - 1] = '\0';
                len_comp--;
            }
            strncpy(comp, sep2 + 1, sizeof(comp) - 1);
            comp[sizeof(comp) - 1] = '\0';

            if (t_step > max_n) {
                info->overflow_count++;
                p = sep2 + 1;
                continue;
            }

            if (strcmp(comp, "HDD") == 0) {
                hdd[t_step - 1] = val;
                has_hdd[t_step - 1] = 1;
            }
            else if (strcmp(comp, "SSD") == 0) {
                ssd[t_step - 1] = val;
                has_ssd[t_step - 1] = 1;
            }
            else if (strcmp(comp, "APP") == 0) {
                app[t_step - 1] = val;
                has_app[t_step - 1] = 1;
            }
            else {
                info->unknown_comp++;
                p = sep2 + 1;
                continue;
            }

            if (t_step > max_t) {
                max_t = t_step;
            }
            any_records = 1;
            p = sep2 + 1;
        }
    }

    fclose(fp);

    if (!any_records || max_t <= 0) {
        *out_n = 0;
        return 0;
    }

    info->read_ok = 1;
    info->max_t = max_t;
    *out_n = max_t;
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