#include <unistd.h>
#include <stdlib.h>
#include <stdio.h>
#include <fcntl.h>
#include <string.h>
#include <sys/wait.h>

void start_monitor() {
    pid_t hub_mon=fork();

    if(hub_mon<0) {
        perror("fork failed in start_monitor()");
        return;
    }

    //parent=city_hub
    if(hub_mon>0) {
        printf("Monitor started in background\n");
        return;
    }

    //child=hub_mon
    int pipefd[2];

    if(pipe(pipefd)<0) {
        perror("pipe failed in start_monitor()");
        exit(1);
    }

    pid_t monitor_pid=fork();

    if(monitor_pid<0) {
        perror("fork failed");
        exit(1);
    }

    //child=monitor
    if(monitor_pid==0) {
        close(pipefd[0]);
        dup2(pipefd[1], STDOUT_FILENO);
        close(pipefd[1]);
        execl("../monitor_reports/monitor_reports", "monitor_reports", NULL);
        perror("exec failed");
        exit(1);
    }

    //parent=hub_mon
    close(pipefd[1]);
    char buffer[256];
    ssize_t bytes=read(pipefd[0], buffer, sizeof(buffer));

    while(bytes>0) {
        buffer[bytes]='\0';
        write(STDOUT_FILENO, "[MONITOR]: ", 11);
        write(STDOUT_FILENO, buffer, bytes);
        bytes=read(pipefd[0], buffer, sizeof(buffer));
    }

    close(pipefd[0]);
    waitpid(monitor_pid, NULL, 0);
    exit(0); //end hub_mon cleanly
}

void calculate_scores(char district_list[]) { 
    char* token=strtok(district_list, " ");

    while(token) {
        int pipefd[2];

        if(pipe(pipefd)<0) {
            perror("pipe failed in calculate_scores()");
            return;
        }

        pid_t pid=fork();

        if(pid<0) {
            perror("fork failed in calculate_scores()");
            return;
        }

        //child=scorer

        if(pid==0) {
            close(pipefd[0]); //close read end of pipe
            dup2(pipefd[1], STDOUT_FILENO);
            close(pipefd[1]);

            execl("../scorer/scorer", "scorer", token, NULL); //compute score workload for district "token"
            perror("exec scorer failed in calculate_scores()");
            exit(1);
        }

        //parent=city_hub

        close(pipefd[1]);
        char buffer[256];
        ssize_t bytes=read(pipefd[0], buffer, sizeof(buffer)-1);

        while(bytes>0) {
            buffer[bytes]='\0';
            printf("%s", buffer);
            bytes=read(pipefd[0], buffer, sizeof(buffer)-1);
        }

        close(pipefd[0]);
        waitpid(pid, NULL, 0);

        token=strtok(NULL, " ");
    }
}

