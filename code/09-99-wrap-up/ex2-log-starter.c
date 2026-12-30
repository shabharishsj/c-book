#include <stdio.h>
#include "ex2-log-starter.h"

/* false if the file cannot be opened. */
bool log_read(const char *name, struct log *log)
{
    FILE *file = fopen(name, "r");
    char line[80] = "";

    while (!feof(file)) {
        double degrees = 0.0;

        fgets(line, sizeof line, file);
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
    return true;
}
