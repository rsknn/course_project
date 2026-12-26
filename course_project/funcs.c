#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "kp.h"

void trim_tail(char* s) {
    int len;

    if (s == NULL) {
        return;
    }
    len = (int)strlen(s);
    while (len > 0) {
        if (s[len - 1] == '\r' || s[len - 1] == '\n' || s[len - 1] == ' ' || s[len - 1] == '\t') {
            s[len - 1] = '\0';
            len--;
        }
        else {
            break;
        }
    }
}

char* skip_delims(char* p) {
    while (*p != '\0') {
        if (*p == ';' || *p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') {
            p++;
        }
        else {
            break;
        }
    }
    return p;
}

int read_telemetry_file(const char* filename, float hdd[], float ssd[], float app[], int has_hdd[], int has_ssd[], int has_app[], int max_n, int* out_n, FileInfo* info) {
    FILE* fp;
    char line[4096];
    char* p;
    char* sep1;
    char* sep2;
    char* next_tok;
    char comp[32];
    float val;
    int t_step;
    int idx;
    int max_t;
    int any_records;
    int i;
    int comp_len;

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

    while (fgets(line, (int)sizeof(line), fp) != NULL) {
        p = skip_delims(line);
        while (*p != '\0') {
            sep1 = strchr(p, ';');
            if (sep1 == NULL) {
                if (info != NULL) {
                    info->bad_records++;
                }
                break;
            }
            *sep1 = '\0';

            sep2 = strchr(sep1 + 1, ';');
            if (sep2 == NULL) {
                if (info != NULL) {
                    info->bad_records++;
                }
                break;
            }
            *sep2 = '\0';
            next_tok = sep2 + 1;

            trim_tail(p);
            trim_tail(sep1 + 1);
            trim_tail(next_tok);

            if (sscanf(p, "%f", &val) != 1 || sscanf(sep1 + 1, "%d", &t_step) != 1) {
                if (info != NULL) {
                    info->bad_records++;
                }
                p = skip_delims(next_tok);
                continue;
            }

            /* Если в next_tok есть ещё ';' (несколько записей в строке), берём только код компонента */
            {
                char* semi_after = strchr(next_tok, ';');
                if (semi_after != NULL) {
                    comp_len = (int)(semi_after - next_tok);
                    if (comp_len >= (int)sizeof(comp)) {
                        comp_len = (int)sizeof(comp) - 1;
                    }
                    memcpy(comp, next_tok, (size_t)comp_len);
                    comp[comp_len] = '\0';
                    trim_tail(comp);
                    next_tok = semi_after + 1;
                }
                else {
                    strncpy(comp, next_tok, sizeof(comp) - 1);
                    comp[sizeof(comp) - 1] = '\0';
                    trim_tail(comp);
                    next_tok = next_tok + strlen(next_tok);
                }
            }

            if (t_step <= 0) {
                if (info != NULL) {
                    info->bad_records++;
                }
                p = skip_delims(next_tok);
                continue;
            }

            if (t_step > max_n) {
                if (info != NULL) {
                    info->overflow_count++;
                }
                p = skip_delims(next_tok);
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
                p = skip_delims(next_tok);
                continue;
            }

            if (t_step > max_t) {
                max_t = t_step;
            }
            any_records = 1;
            p = skip_delims(next_tok);
        }
    }

    fclose(fp);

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
