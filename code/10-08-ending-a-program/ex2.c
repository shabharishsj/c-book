#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

static const char lock_name[] = "ex2.lock";

static bool exists(const char *name)
{
    FILE *file = fopen(name, "r");

    if (file == NULL) {
        return false;
    }
    fclose(file);
    return true;
}

static void unlock(void)
{
    remove(lock_name);
}

/* false if another program holds the lock. */
static bool lock(void)
{
    FILE *file = fopen(lock_name, "wx");        /* x: fails if it exists */

    if (file == NULL) {
        return false;
    }
    fclose(file);
    if (atexit(unlock) != 0) {
        unlock();
        return false;
    }
    return true;
}

static void check(void)
{
    printf("at the end: %s\n", exists(lock_name) ? "still there" : "gone");
}

int main(void)
{
    if (atexit(check) != 0) {
        return EXIT_FAILURE;
    }
    printf("first: %s\n", lock() ? "locked" : "busy");
    printf("second: %s\n", lock() ? "locked" : "busy");
    printf("in between: %s\n", exists(lock_name) ? "there" : "gone");
    exit(EXIT_SUCCESS);
}
