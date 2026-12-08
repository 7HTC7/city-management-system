#include <stdio.h>
#include <fcntl.h>
#include <errno.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include "commands.h"
#include "utils.h"
#include "report.h"

void add_district(char* district_id, char* role, char* user) { //add district
    //check permission
    if(strcmp(role, "manager")!=0) {
        printf("Permission denied: only manager can create districts!\n");
        return;
    }

    char district_path[256];
    snprintf(district_path, sizeof(district_path), "data/%s", district_id);

    if(mkdir("data", 0750)!=0) { //ensure data directory exists
        if(errno!=EEXIST) { 
            perror("mkdir failed in add()");
            return;
        }
    }

    if(mkdir(district_path, 0750)!=0) { //add district directory
        if(errno!=EEXIST) {
            perror("mkdir failed in add()");
            return;
        }
    }
    
    char report_path[256];
    char district_cfg_path[256];
    char logged_district_path[256];

    snprintf(report_path, sizeof(report_path), "data/%s/reports.dat", district_id);
    snprintf(district_cfg_path, sizeof(district_cfg_path), "data/%s/district.cfg", district_id);
    snprintf(logged_district_path, sizeof(logged_district_path), "data/%s/logged_district", district_id);

    //create the district files
    int fd_rep=open(report_path, O_CREAT | O_RDWR, 0664); 
    int fd_cfg=open(district_cfg_path, O_CREAT | O_RDWR, 0640);
    int fd_log=open(logged_district_path, O_CREAT | O_RDWR, 0644);

    if(fd_rep<0 || fd_cfg<0 || fd_log<0) {
        perror("open failed in add()");
        if(fd_rep>=0) close(fd_rep);
        if(fd_cfg>=0) close(fd_cfg);
        if(fd_log>=0) close(fd_log);
        return;
    }

    close(fd_rep);
    close(fd_cfg);
    close(fd_log);

    //set permissions
    chmod(district_path, 0750);
    chmod(report_path, 0664);
    chmod(district_cfg_path, 0640);
    chmod(logged_district_path, 0644);

    char linkname[256];
    snprintf(linkname, sizeof(linkname), "active_reports-%s", district_id);

    unlink(linkname); //remove old link if exists
    if(symlink(report_path, linkname)!=0) { //create symlink
        perror("symlink failed in add()");
    }

    //initialize config file
    fd_cfg=open(district_cfg_path, O_WRONLY | O_TRUNC, 0640); //open file in write-only and erase previous content
    if(fd_cfg<0) {
        perror("open failed in add()");
        return;
    }

    //write threshold value to config file
    char* buf="threshold=2\n";
    if(write(fd_cfg, buf, strlen(buf))<0) {
        close(fd_cfg);
        perror("write failed in add()");
        return;
    }

    close(fd_cfg);
    log_action(district_id, role, user, "add_district");
}

//add report
void add(char* district_id, char* role, char* user, char* report_id, char* latitude, char* longitude, char* category, char* severity, char* description) {
    char path[256];
    snprintf(path, sizeof(path), "data/%s/reports.dat", district_id);

    if(check_write_permission(role, path)!=1) {
        return;
    }

    int fd=open(path, O_WRONLY | O_APPEND | O_CREAT, 0644); //use O_CREAT if file doesn't exist yet
    if(fd<0) {
        perror("open failed in add_report()");
        log_action(district_id, role, user, "add_report - monitor could not be informed");
        return;
    }

    Report r;
    memset(&r, 0, sizeof(Report));

    r.report_id=atoi(report_id);
    snprintf(r.inspector_name, sizeof(r.inspector_name), "%s", user);
    r.latitude=strtof(latitude, NULL);
    r.longitude=strtof(longitude, NULL);
    snprintf(r.category, sizeof(r.category), "%s", category);
    r.severity=atoi(severity);
    r.timestamp=time(NULL);
    snprintf(r.description, sizeof(r.description), "%s", description);

    if(write(fd, &r, sizeof(Report))<0) {
        perror("write failed in add_test_report()");
        log_action(district_id, role, user, "add_report - monitor could not be informed");
        close(fd);
        return;
    }

    close(fd);

    notify_monitor(district_id, role, user);
    log_action(district_id, role, user, "add");
}

void list(char* district_id, char* role, char* user) {
    char report_path[256];
    snprintf(report_path, sizeof(report_path), "data/%s/reports.dat", district_id);

    if(check_read_permission(role, report_path)!=1) {
        return;
    }

    struct stat lst;
    char link[256];
    snprintf(link, sizeof(link), "active_reports-%s", district_id);

    //check for dangling symlink
    if(lstat(link, &lst)==0) {
        if(S_ISLNK(lst.st_mode)) {
            struct stat target;
            if(stat(link, &target)!=0) {
                printf("Warning: dangling symlink %s\n", link);
            }
        }
    }

    struct stat st;
    if(stat(report_path, &st)!=0) {
        perror("stat failed in list()");
        return;
    }

    printf("reports.dat information:\n");

    printf("Permission bits: ");
    print_permissions(st.st_mode);

    printf("\nSize: %ld bytes\n", st.st_size);

    char* time=ctime(&st.st_mtime); //convert time_t to human-readable format
    printf("Last modified: %s", time);

    int fd_rep=open(report_path, O_RDONLY); 
    if(fd_rep<0) {
        perror("open failed in list()");
        return;
    }

    if(st.st_size==0) {
        printf("No reports found\n");
        close(fd_rep);
        return;
    }

    //print reports
    printf("\n--- Reports ---\n");

    Report r;
    while(read(fd_rep, &r, sizeof(Report))>0) {
        printf("ID: %d | Inspector: %s | Category: %s | Severity: %d\n",
            r.report_id, r.inspector_name, r.category, r.severity);
    }
    printf("\n");

    close(fd_rep);
    log_action(district_id, role, user, "list");
}

void view(char* district_id, char* report_id, char* role, char* user) {
    char report_path[256];
    snprintf(report_path, sizeof(report_path), "data/%s/reports.dat", district_id);

    if (check_read_permission(role, report_path)!=1) {
        return;
    }

    int fd_rep=open(report_path, O_RDONLY); 
    if(fd_rep<0) {
        perror("open failed in view()");
        return;
    }

    Report r;
    int found=0;

    while(read(fd_rep, &r, sizeof(Report))>0) {
        if(r.report_id==atoi(report_id)) {
            print_report(&r);
            found=1;
            break;
        }
    }

    if(!found) {
        printf("Report with ID %s not found\n", report_id);
    }

    close(fd_rep);
    log_action(district_id, role, user, "view");
}

void remove_report(char* district_id, char* report_id, char* role, char* user) {
    if(strcmp(role, "manager")!=0) {
        printf("Permission denied: only manager can remove reports!\n");
        return;
    }

    char report_path[256];
    snprintf(report_path, sizeof(report_path), "data/%s/reports.dat", district_id);

    struct stat st;
    if(stat(report_path, &st)!=0) {
        perror("stat failed in remove_report()");
        return;
    }

    mode_t mode=st.st_mode;

    //check permission
    if(!(mode & S_IWUSR)) {
        printf("Permission denied: manager cannot write to reports.dat\n");
        return;
    }

    int fd=open(report_path, O_RDWR);
    if(fd<0) {
        perror("open failed in remove_report()");
        return;
    }

    Report r;
    int found=0;
    int id=atoi(report_id);
    off_t pos=0;

    while(read(fd, &r, sizeof(Report))>0) {
        if(r.report_id==id) {
            found=1;
            break;
        }
        pos+=sizeof(Report);
    }

    if(!found) {
        printf("Report with ID %d not found\n", id);
        close(fd);
        return;
    }

    off_t next_pos=pos+sizeof(Report); //skip over target report
    Report temp;

    //shift records left
    while(1) {
        lseek(fd, next_pos, SEEK_SET);

        ssize_t bytes=read(fd, &temp, sizeof(Report)); //read next report
        if(bytes==0) break; //EOF reached
        if(bytes<0) {
            perror("read failed in remove_report()");
            break;
        }

        lseek(fd, pos, SEEK_SET);

        if(write(fd, &temp, sizeof(Report))<0) { //copy next report onto current report
            perror("write failed in remove_report()");
            break;
        }

        pos+=sizeof(Report); //jump over copied report
        next_pos+=sizeof(Report);
    }

    off_t new_size=st.st_size-sizeof(Report); //subtract removed report size

    if(ftruncate(fd, new_size)!=0) { //truncate file
        perror("ftruncate failed in remove_report()");
    }

    close(fd);
    log_action(district_id, role, user, "remove_report");
}

void update_threshold(char* district_id, char* value, char* role, char* user)  {
    if(strcmp(role, "manager")!=0) {
        printf("Permission denied: only manager can update threshold!\n");
        return;
    }

    //update threshold value
    int val=atoi(value);
    if (val<1 || val>3) {
        printf("Invalid threshold value!\n");
        return;
    }

    char district_cfg_path[256];
    snprintf(district_cfg_path, sizeof(district_cfg_path), "data/%s/district.cfg", district_id);

    if(check_write_permission(role, district_cfg_path)!=1) return;
    if(check_file_permissions(district_cfg_path, 0640)!=1) return;
    
    int fd=open(district_cfg_path, O_WRONLY | O_TRUNC);
    if(fd<0) {
        perror("open failed in update_threshold()");
        return;
    }

    char buf[32];
    snprintf(buf, sizeof(buf), "threshold=%d\n", val);

    if(write(fd, buf, strlen(buf))<0) {
        perror("write failed in update_threshold()");
    }

    close(fd);
    log_action(district_id, role, user, "update_threshold");
}

void filter(char* district_id, char* role, char* conditions[], unsigned int nr_conditions, char* user) {
    char report_path[256];
    snprintf(report_path, sizeof(report_path), "data/%s/reports.dat", district_id);

     if(check_read_permission(role, report_path)!=1) {
        return;
    }

    int fd=open(report_path, O_RDONLY);
    if(fd<0) {
        perror("open failed in filter()");
        return;
    }

    Report r;
    char field[50];
    char op[5];
    char value[50];

    while(1) {
        ssize_t bytes=read(fd, &r, sizeof(Report)); //read report
        if(bytes==0) break; //EOF reached
        if(bytes<0) {
            perror("read failed in filter()");
            break;
        }

        int match=1;

        for(int i=0; i<nr_conditions; i++) {
            if(!parse_condition(conditions[i], field, op, value)) {
                printf("Invalid condition: %s\n", conditions[i]);
                match=0;
                break;
            }

            if(!match_condition(&r, field, op, value)) {
                match=0;
                break;
            }
        }

        if(match==1) {
            print_report(&r);
        }
    }

    close(fd);
    log_action(district_id, role, user, "filter");
}

void remove_district(char* district_id, char* role) {
    if(strcmp(role, "manager")!=0) {
        printf("Permission denied: only manager can remove district!\n");
        return;
    }

    if(strlen(district_id)==0) { //ensure district folder exists before removing it
        printf("Invalid district_id\n");
        return;
    }

    //create a child process to run the rm command
    pid_t child_pid=fork();

    if(child_pid<0) {
        perror("fork failed in remove_district()");
        return;
    }

    if(child_pid==0) {
        char district_path[256];
        snprintf(district_path, sizeof(district_path), "data/%s", district_id);

        if(execlp("rm", "rm", "-rf", district_path, NULL)==-1) {
            perror("execlp failed in remove_district()");
            _exit(1); //failure
        }
    }

    //parent waits for child (rm) to finish before continuing
    int status;
    if(wait(&status)==-1) {
        perror("wait failed in remove_district()");
        return;
    }

    char linkname[256];
    snprintf(linkname, sizeof(linkname), "active_reports-%s", district_id);

    if(unlink(linkname)!=0) {
        perror("unlink failed in remove_district()");
    }
}