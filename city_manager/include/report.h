#ifndef REPORT_H
#define REPORT_H

#include <time.h>

#define NAME_LEN 50
#define CATEGORY_LEN 30
#define DESCRIPTION_LEN 200

typedef struct Report {
    int report_id;
    char inspector_name[NAME_LEN];
    float latitude;
    float longitude;
    char category[CATEGORY_LEN];
    int severity;
    time_t timestamp;
    char description[DESCRIPTION_LEN];
} Report;

void print_report(Report *r);

#endif