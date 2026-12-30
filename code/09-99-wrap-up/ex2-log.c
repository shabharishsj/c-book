#include <stdio.h>
#include "ex2-log.h"

int lines_skipped = 0;

bool log_read(const char *name, struct log *log)
{
    FILE *file = fopen(name, "r");
    char line[80] = "";

    if (file == NULL) {
        return false;
    }
    while (fgets(line, sizeof line, file) != NULL) {
        double degrees = 0.0;

        if (sscanf(line, "%lf", &degrees) != 1) {
            lines_skipped++;
            continue;
        }

        int tenths = (int)(degrees * 10.0 + 0.5);

        log->count++;
        if (tenths > LIMIT * 10) {
            log->above++;
        }
        if (log->count == 1 || tenths > log->highest) {
            log->highest = tenths;
        }
    }
    fclose(file);
    return true;
}
