#include <stdio.h>
#include "ex2-log-starter.h"

int main(int argc, char *argv[])
{
    struct log log = {0};

    if (argc != 2) {
        fprintf(stderr, "Usage: log FILE\n");
        return 2;
    }
    if (!log_read(argv[1], &log)) {
        perror(argv[1]);
        return 1;
    }
    printf("%d readings, %d skipped\n", log.count, lines_skipped);
    printf("highest %d.%d\n", log.highest / 10, log.highest % 10);
    printf("above 21 degrees: %d\n", log.above);
    return 0;
}
