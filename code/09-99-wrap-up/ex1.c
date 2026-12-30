#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "commands.h"
#include "device.h"
#include "storage.h"

enum { FAILED = 1, WRONG_USE = 2 };

/* The strongest wins: the option, then the environment, then the start value. */
static const char *choose_file(int argc, char *argv[])
{
    const char *name = getenv("THERMOSTAT_FILE");

    if (argc == 3 && strcmp(argv[1], "-f") == 0) {
        return argv[2];
    }
    if (argc != 1) {
        return NULL;
    }
    return name != NULL && name[0] != '\0' ? name : "thermostat.conf";
}

/* false if the program should not go on with this file. */
static bool load(const char *name, struct settings *s)
{
    switch (storage_load(name, s)) {
    case STORAGE_OK:
        printf("Settings from %s.\n", name);
        return true;
    case STORAGE_MISSING:
        printf("No settings yet.\n");
        return true;
    case STORAGE_DAMAGED:
        fprintf(stderr, "thermostat: %s is damaged, some start values are used\n", name);
        return true;
    case STORAGE_NEWER:
        fprintf(stderr, "thermostat: %s belongs to a newer version\n", name);
        return false;
    case STORAGE_FAILED:
        fprintf(stderr, "thermostat: %s: %s\n", name, strerror(errno));
        return false;
    }
    return false;
}

int main(int argc, char *argv[])
{
    struct thermostat t = {
        .settings = {.target = START_TARGET, .mode = MODE_AUTO},
        .room = START_ROOM
    };
    const char *file_name = choose_file(argc, argv);

    if (file_name == NULL) {
        fprintf(stderr, "Usage: thermostat [-f FILE]\n");
        return WRONG_USE;
    }
    printf("THERMOSTAT 5\n");
    if (!load(file_name, &t.settings)) {
        return FAILED;
    }
    commands_run(&t, file_name);
    printf("Goodbye.\n");
    return 0;
}
