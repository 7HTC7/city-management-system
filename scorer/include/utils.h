#ifndef UTILS_H
#define UTILS_H

#define NAME_LEN 50

typedef struct Inspector {
    char inspector_name[NAME_LEN];
    int workload_score;
} Inspector;

void compute_workload_score(char* district_id);

#endif