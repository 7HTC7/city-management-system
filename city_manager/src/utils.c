#include <time.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <stdlib.h>
#include <signal.h>
#include <ctype.h>
#include "utils.h"
#include "report.h"

int check_write_permission(char* role, char path[]) {
    if(role==NULL) return -1;

    struct stat st;
    if(stat(path, &st)!=0) {
        perror("stat failed in check_write_permission()");
        return -1;
    }

    mode_t mode=st.st_mode;

    if(strcmp(role, "manager")==0) {
        if(!(mode & S_IWUSR)) {
            printf("Permission denied: manager has no write permission\n");
            return 0;
        }
    }

    else if(strcmp(role, "inspector")==0) {
        if(!(mode & S_IWGRP)) {
            printf("Permission denied: inspector has no write permission\n");
            return 0;
        }
    }

    else {
        printf("Invalid role: %s\n", role);
        return -1;
    }

    return 1; //success
}

int check_read_permission(char* role, char path[]) {
    if(role==NULL) return -1; //invalid

    struct stat st;
    if(stat(path, &st)!=0) {
        perror("stat failed in check_read_permission()");
        return -1; //error
    }

    mode_t mode=st.st_mode;

    if(strcmp(role, "manager")==0) {
        if(!(mode & S_IRUSR)) {
            printf("Permission denied: manager has no read permission\n");
            return 0; //no permission
        }
    }

    else if(strcmp(role, "inspector")==0) {
        if(!(mode & S_IRGRP)) {
            return 0; //no permission
        }
    }

    else {
        printf("Invalid role: %s\n", role);
        return -1; //invalid
    }

    return 1; //success
}

int check_file_permissions(char* path, unsigned int permissions) {
    struct stat st;
    if(stat(path, &st)!=0) {
        perror("stat failed in check_file_permissions()");
        return -1; //error
    }

    if((st.st_mode & 0777)!=permissions) { 
        printf("Permission bits don't match required %o!\n", permissions);
        return 0; //unmatched permissions
    }

    return 1; //success
}

int valid_district_id(const char* id) {
    size_t len=strlen(id);
    if(len==0 || len>=64) return 0;

    for(size_t i=0; i<len; i++) {
        if(!isalnum((unsigned char)id[i]) && id[i]!='_' && id[i]!='-') {
            return 0; //rejects '/', '.', spaces etc
        }
    }
    
    return 1;
}

void log_action(char* district_id, char* role, char* user, char* action) {
    char logged_district_path[256];
    snprintf(logged_district_path, sizeof(logged_district_path), "data/%s/logged_district", district_id);

    int fd_log=open(logged_district_path, O_WRONLY | O_APPEND, 0644);
    if(fd_log<0) {
        perror("log open failed in log_action()");
        return;
    }

    time_t now=time(NULL);
    char timebuf[64];
    strncpy(timebuf, ctime(&now), sizeof(timebuf)); //ctime appends '\n' at the end
    timebuf[strcspn(timebuf, "\n")]='\0';

    char buffer[512];
    snprintf(buffer, sizeof(buffer), "[%s] [%s] [%s] %s\n", timebuf, role, user, action);

    if(write(fd_log, buffer, strlen(buffer))<0) {
        perror("write failed in log_action()");
    }

    close(fd_log);
}

void print_permissions(mode_t mode) {
    char aux[10];

    aux[0]=(mode & S_IRUSR) ? 'r' : '-';
    aux[1]=(mode & S_IWUSR) ? 'w' : '-';
    aux[2]=(mode & S_IXUSR) ? 'x' : '-';

    aux[3]=(mode & S_IRGRP) ? 'r' : '-';
    aux[4]=(mode & S_IWGRP) ? 'w' : '-';
    aux[5]=(mode & S_IXGRP) ? 'x' : '-';

    aux[6]=(mode & S_IROTH) ? 'r' : '-';
    aux[7]=(mode & S_IWOTH) ? 'w' : '-';
    aux[8]=(mode & S_IXOTH) ? 'x' : '-';

    aux[9]='\0';

    printf("%s", aux);
}

int parse_condition(const char *input, char *field, char *op, char *value) {
    return sscanf(input, "%[^:]:%[^:]:%s", field, op, value)==3;
}

int match_condition(Report *r, const char *field, const char *op, const char *value) {
    if(strcmp(field, "severity")==0) {
        int v=atoi(value);

        if(strcmp(op, "==")==0) return r->severity==v;
        if(strcmp(op, "!=")==0) return r->severity!=v;
        if(strcmp(op, ">")==0) return r->severity>v;
        if(strcmp(op, "<")==0) return r->severity<v;
        if(strcmp(op, ">=")==0) return r->severity>=v;
        if(strcmp(op, "<=")==0) return r->severity<=v;
    }

    if(strcmp(field, "category")==0) {
        if(strcmp(op, "==")==0) return strcmp(r->category, value)==0;
        if(strcmp(op, "!=")==0) return strcmp(r->category, value)!=0;
    }

    if(strcmp(field, "inspector")==0) {
        if(strcmp(op, "==")==0) return strcmp(r->inspector_name, value)==0;
        if(strcmp(op, "!=")==0) return strcmp(r->inspector_name, value)!=0;
    }

    if(strcmp(field, "timestamp")==0) {
        time_t v=(time_t)atol(value);

        if(strcmp(op, "==")==0) return r->timestamp==v;
        if(strcmp(op, "!=")==0) return r->timestamp!=v;
        if(strcmp(op, ">")==0) return r->timestamp>v;
        if(strcmp(op, "<")==0) return r->timestamp<v;
        if(strcmp(op, ">=")==0) return r->timestamp>=v;
        if(strcmp(op, "<=")==0) return r->timestamp<=v;
    }

    return 0;
}

void notify_monitor(char* district_id, char* role, char* user) {
    int fd_monitor=open("../.monitor_pid", O_RDONLY);
    if(fd_monitor<0) {
        log_action(district_id, role, user, "add_report - monitor could not be informed");
        return;
    }

    char buf[32];

    ssize_t bytes=read(fd_monitor, buf, sizeof(buf)-1);
    if(bytes<=0) {
        perror("read failed in notify_monitor()");
        log_action(district_id, role, user, "add_report - monitor could not be informed");
        close(fd_monitor);
        return;
    }

    buf[bytes]='\0';

    pid_t monitor_pid=atoi(buf);

    if(kill(monitor_pid, SIGUSR1)==-1) {
        perror("kill failed in notify_monitor()");
        log_action(district_id, role, user, "add_report - monitor could not be informed");
        close(fd_monitor);
        return;
    }

    log_action(district_id, role, user, "add_report - monitor notified");
    close(fd_monitor);
}