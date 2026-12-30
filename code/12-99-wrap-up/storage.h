#ifndef STORAGE_H
#define STORAGE_H

#include <stdbool.h>
#include <stdio.h>
#include "device.h"

enum storage_result {
    STORAGE_OK,
    STORAGE_MISSING,            /* there is no such file yet */
    STORAGE_DAMAGED,            /* some lines were not usable, the rest was read */
    STORAGE_NEWER,              /* from a newer program: nothing was read */
    STORAGE_FAILED              /* the file could not be read. See errno. */
};

/* Changes *s only where the file has a usable value. */
enum storage_result storage_read(FILE *in, struct settings *s);
enum storage_result storage_load(const char *name, struct settings *s);

/* false if something went wrong. Then, the old file is still there. */
bool storage_write(FILE *out, const struct settings *s);
bool storage_save(const char *name, const struct settings *s);

#endif
