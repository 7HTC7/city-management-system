#include <unistd.h>
#include <signal.h>
#include <stdio.h>
#include <string.h>

#include "utils.h"

int main(int argc, char* argv[]) {
    pid_t existing_pid;
    int check=check_monitor_pid(&existing_pid);

    if(check==1) { //another monitor is active
        char buffer[128];
        snprintf(buffer, sizeof(buffer), "Error: monitor with PID=%d already exists!\n", existing_pid);
        write(STDOUT_FILENO, buffer, strlen(buffer));
        return 1;
    }
    else if(check==-1) {
        write(STDERR_FILENO, "Error checking monitor pid\n", 28);
        return 1;
    }

    pid_t pid=getpid();
    store_pid(pid);

    char buffer[128];
    snprintf(buffer, sizeof(buffer), "Monitor with PID=%d started\n", pid);
    write(STDOUT_FILENO, buffer, strlen(buffer));
    
    struct sigaction sa1, sa2;
    
    sa1.sa_handler=handle_sigusr1; //when sigusr1 happens call this function
    sigemptyset(&sa1.sa_mask);
    sa1.sa_flags=0;
    sigaction(SIGUSR1, &sa1, NULL);

    sa2.sa_handler=handle_sigint;
    sigemptyset(&sa2.sa_mask);
    sa2.sa_flags=0;
    sigaction(SIGINT, &sa2, NULL);

    //sleep until any signal arrives
    while(1) {
        pause();
    }

    return 0;
}