#include "commands.h"
#include <unistd.h>
#include <string.h>
#include <sys/wait.h>

int main() {
    char cmd[256];

    while(1) {
        while(waitpid(-1, NULL, WNOHANG)>0); //reap finished children (no zombies)

        write(1, "city_hub> ", 10);
        ssize_t bytes=read(0, cmd, sizeof(cmd)-1);
        if(bytes<=0) break;
        cmd[bytes]='\0';
        cmd[strcspn(cmd, "\n")]='\0'; //strip newline only if present

        if(strcmp(cmd, "start_monitor")==0) {
            start_monitor();
        }

        else if(strncmp(cmd, "calculate_scores ", 17)==0 && strlen(cmd)>17) {
            calculate_scores(cmd+17);
        }
        
        else {
            write(1, "Unknown command\n", 16); //16, not 17: don't write the '\0'
        }
    }

    return 0;
}