#include "parts.h"

#include <stdlib.h>

int part_fail_at;
int part_calls;
int part_open;

/* Counts the call. Returns true if it should fail. */
static bool fails_now(void)
{
    part_calls++;
    return part_calls == part_fail_at;
}

int *part_memory(size_t count)
{
    int *memory = fails_now() ? NULL : calloc(count, sizeof *memory);

    part_open += memory != NULL;
    return memory;
}

void part_free(int *memory)
{
    part_open -= memory != NULL;
    free(memory);
}

FILE *part_log_open(void)
{
    FILE *log = fails_now() ? NULL : tmpfile();

    part_open += log != NULL;
    return log;
}

void part_log_close(FILE *log)
{
    part_open--;
    fclose(log);
}

bool part_pump_on(void)
{
    if (fails_now()) {
        return false;
    }
    part_open++;
    return true;
}

void part_pump_off(void)
{
    part_open--;
}
