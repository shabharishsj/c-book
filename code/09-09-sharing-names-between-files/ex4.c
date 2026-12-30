#include <stdio.h>
#include <string.h>
#include "ex4-log.h"

int main(void)
{
    char line[100] = "";

    while (fgets(line, sizeof line, stdin) != NULL) {
        line[strcspn(line, "\n")] = '\0';
        log_add(line);
    }
    log_print();
    if (log_total() == 0) {
        printf("nothing\n");
    }
    return 0;
}
