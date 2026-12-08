#include <stdio.h>
#include <time.h>
#include "report.h"
#include "utils.h"

void print_report(Report *r) {
    printf("ID: %d\n", r->report_id);
    printf("Inspector: %s\n", r->inspector_name);
    printf("Location: (%f, %f)\n", r->latitude, r->longitude);
    printf("Category: %s\n", r->category);
    printf("Severity: %d\n", r->severity);
    char *t=ctime(&r->timestamp);
    printf("Timestamp: %s", t);
    printf("Description: %s\n\n", r->description);
}