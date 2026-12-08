#include <stdio.h>
#include <fcntl.h>
#include <string.h>
#include <stdlib.h>
#include <signal.h>
#include <unistd.h>     
#include "utils.h"

void store_pid(pid_t pid) {
    char monitor_pid_path[64];
    snprintf(monitor_pid_path, sizeof(monitor_pid_path), "../.monitor_pid");

    int fd=open(monitor_pid_path, O_CREAT | O_WRONLY | O_TRUNC, 0644);
    if(fd<0) {
        perror("open failed in store_pid()");
        return;
    }

    char buf[32];
    snprintf(buf, sizeof(buf), "%d", pid);

    if(write(fd, buf, strlen(buf))<0) {
        perror("write failed in store_pid()");
    }

    close(fd);
}

void handle_sigusr1(int sig) {
    const char *msg="Received SIGUSR1: new report added\n";
    write(STDOUT_FILENO, msg, sizeof("Received SIGUSR1: new report added\n")-1); //safer to use write instead of printf
}

void handle_sigint(int sig) { //terminate program
    const char *msg="Received SIGINT: closing monitor\n";
    write(STDOUT_FILENO, msg, sizeof("Received SIGINT: closing monitor\n")-1); //async-signal-safe
    unlink("../.monitor_pid"); //delete file when SIGINT is received
    _exit(0); //kill process immediately, safer than exit(0)
}

int check_monitor_pid(pid_t* monitor_pid) {
    char monitor_pid_path[64];
    snprintf(monitor_pid_path, sizeof(monitor_pid_path), "../.monitor_pid");

    int fd_monitor=open(monitor_pid_path, O_RDONLY);
    if(fd_monitor<0) {
        return 0; //file doesn't exist
    }

    char buf[32];
    ssize_t bytes=read(fd_monitor, buf, sizeof(buf)-1);

    if(bytes<0) {
        close(fd_monitor);
        return -1; //error
    }
    close(fd_monitor);

    buf[bytes]='\0';
    *monitor_pid = atoi(buf);
    if (*monitor_pid<=0) return 0; //file is empty or corrupt

    //check if process actually exists
    if(kill(*monitor_pid, 0)==0) {
        return 1; //monitor is alive
    }

    return 0; //dead process
}