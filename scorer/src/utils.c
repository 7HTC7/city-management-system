#include <fcntl.h>
#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include "utils.h"
#include "report.h"

#define MAX_INSPECTORS 100

void compute_workload_score(char* district_id) {
    if(strchr(district_id, '/') || strstr(district_id, "..")) {
        fprintf(stderr, "Invalid district_id\n");
        return;
    }

    char report_path[256];
    snprintf(report_path, sizeof(report_path), "../city_manager/data/%s/reports.dat", district_id);

    int fd_rep=open(report_path, O_RDONLY); //read-only
    if(fd_rep<0) {
        perror("open failed in compute_workload_score()");
        return;
    }

    Inspector inspectors[MAX_INSPECTORS];
    int count=0;
    Report r;

    while(read(fd_rep, &r, sizeof(Report))>0) {
        int found=0;

        for(int i=0; i<count; i++) {
            if(strcmp(inspectors[i].inspector_name, r.inspector_name)==0) {
                found=1;
                inspectors[i].workload_score+=r.severity;
                break;
            }
        }

        if(!found) {
            if(count>=MAX_INSPECTORS) {
                fprintf(stderr, "Too many inspectors, ignoring extras\n");
                continue;
            }

            snprintf(inspectors[count].inspector_name, sizeof(inspectors[count].inspector_name), "%s", r.inspector_name);
            inspectors[count].workload_score=r.severity;
            count++;
        }

    }

    printf("District %s\n", district_id);

    for(int i=0; i<count; i++) {
        printf("Inspector %s: workload score=%d\n", inspectors[i].inspector_name, inspectors[i].workload_score);
    }
    printf("\n");

    close(fd_rep);
} 