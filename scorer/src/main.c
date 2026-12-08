#include "utils.h"
#include <stdio.h>

int main(int argc, char* argv[]) {
    if(argc<2) {
        fprintf(stderr, "Provide district!\n");
        return 1;
    }

    compute_workload_score(argv[1]);
    return 0;
}