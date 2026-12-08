#ifndef UTILS_H
#define UTILS_H

#include <sys/types.h>

void store_pid(pid_t pid);
void handle_sigint(int sig);
void handle_sigusr1(int sig);
int check_monitor_pid(pid_t* monitor_pid);

#endif
