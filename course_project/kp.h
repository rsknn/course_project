#ifndef KP_H
#define KP_H

#define MAX_POINTS 128

typedef struct {
    int time;
    int type;
} Incident;

typedef struct {
    int read_ok;
    int bad_records;
    int unknown_comp;
    int overflow_count;
    int max_t;
} FileInfo;

void trim_tail(char* s);
char* skip_delims(char* p);
int read_telemetry_file(const char* filename, float hdd[], float ssd[], float app[], int has_hdd[], int has_ssd[], int has_app[], int max_n, int* out_n, FileInfo* info);
int calc_q(float x_cur, float x_prev, float* out_q);
int evaluate_state(float q, float l_crit);
int check_incident(int st_hdd, int st_ssd, int st_app);
float calc_mean(float arr[], int n);
float calc_min(float arr[], int n);
float calc_max(float arr[], int n);

#endif
