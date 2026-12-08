#include <stdio.h>
#include <string.h>
#include "report.h"
#include "utils.h"
#include "commands.h"

int main(int argc, char* argv[]) {
    if(argc<2) {
        fprintf(stderr, "Provide command!\n");
        return 1;
    }

    char* role=NULL;
    char* user=NULL;
    char* command=NULL;
    char* district_id=NULL;
    char* extras[argc];
    unsigned int extras_count=0;

    for(int i=1; i<argc; i++) { //skip program name
        if(strcmp(argv[i], "--role")==0 && i+1<argc) { //role
            role=argv[++i];
        }
        else if(strcmp(argv[i], "--user")==0 && i+1<argc) { //user
            user=argv[++i];
        }
        else {
            if(strncmp(argv[i], "--", 2)==0) { //command
                command=argv[i]+2; //skip "--"

                if(i+1<argc) { //district_id
                    district_id=argv[++i];
                } else {
                    fprintf(stderr, "Missing district_id!\n");
                    return 2;
                }

                while(i+1<argc){ //extras
                    if(extras_count>=argc) {
                        fprintf(stderr, "Too many arguments!\n");
                        return 3;
                    }

                    extras[extras_count]=argv[++i];
                    extras_count++;
                }

                break;
            }
        }                                                               
    }

    if(!role || !command || !user || !district_id) {
        fprintf(stderr, "Invalid arguments!\n");
        return 3;
    }

    if(!valid_district_id(district_id)) {
        fprintf(stderr, "Invalid district_id (use only letters, digits, '_' and '-')\n");
        return 5;
    }

    if(strcmp(command, "add_district")==0) {
        add_district(district_id, role, user);
    }
  
    else if(strcmp(command, "add")==0) {
        if(extras_count<6) { 
            fprintf(stderr, "Missing arguments for add_report!\n");
            return 4;
        }

        add(district_id, role, user, extras[0], extras[1], extras[2], extras[3], extras[4], extras[5]);
    }

    else if(strcmp(command, "list")==0) {
        list(district_id, role, user);
    }

    else if(strcmp(command, "view")==0) {
        if(extras_count<1) {
            fprintf(stderr, "Missing report_id!\n");
            return 4;
        }

        view(district_id, extras[0], role, user);
    }

    else if(strcmp(command, "remove_report")==0) {
        if(extras_count<1) {
            fprintf(stderr, "Missing report_id!\n");
            return 4;
        }

        remove_report(district_id, extras[0], role, user);
    }

    else if(strcmp(command, "update_threshold")==0) {
        if(extras_count<1) {
            fprintf(stderr, "Missing value!\n");
            return 4;
        }

        update_threshold(district_id, extras[0], role, user);
    }

    else if(strcmp(command, "filter")==0) {
        if(extras_count<1) {
            fprintf(stderr, "Missing condition!\n");
            return 4;
        }

        filter(district_id, role, extras, extras_count, user);
    }

    else if(strcmp(command, "remove_district")==0) {
        remove_district(district_id, role);
    }

    else {
        printf("Unknown command!\n");
        return 0;
    }
    
    return 0;
}