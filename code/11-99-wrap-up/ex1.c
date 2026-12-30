#include <errno.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "commands.h"
#include "device.h"
#include "moment.h"
#include "storage.h"

/* The build system knows the version. Without one, nobody does. */
#ifndef THERMOSTAT_VERSION
#define THERMOSTAT_VERSION "unknown"
#endif

enum { FAILED = 1, WRONG_USE = 2 };

struct options {
    const char *settings;
    const char *journal;
    time_t start;
};

/* A message on stderr, with the name of the program in front. */
__attribute__((format(printf, 1, 2)))
static void complain(const char *format, ...)
{
    va_list args;

    fprintf(stderr, "thermostat: ");
    va_start(args, format);
    vfprintf(stderr, format, args);
    va_end(args);
    fprintf(stderr, "\n");
}

/* Changes only what the user has named. false for wrong options. */
static bool read_options(int argc, char *argv[], struct options *o)
{
    for (int i = 1; i < argc; i += 2) {
        if (i + 1 == argc) {
            return false;                       /* the value is missing */
        }
        if (strcmp(argv[i], "-f") == 0) {
            o->settings = argv[i + 1];
        } else if (strcmp(argv[i], "-j") == 0) {
            o->journal = argv[i + 1];
        } else if (strcmp(argv[i], "-t") != 0 || !moment_parse(argv[i + 1], &o->start)) {
            return false;
        }
    }
    return true;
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
        complain("%s is damaged, some start values are used", name);
        return true;
    case STORAGE_NEWER:
        complain("%s belongs to a newer version", name);
        return false;
    case STORAGE_FAILED:
        complain("%s: %s", name, strerror(errno));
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
    const char *from_environment = getenv("THERMOSTAT_FILE");
    struct options o = {
        .settings = "thermostat.conf", .journal = "thermostat.log", .start = time(NULL)
    };

    if (from_environment != NULL && from_environment[0] != '\0') {
        o.settings = from_environment;
    }
    if (argc == 2 && strcmp(argv[1], "--version") == 0) {
        printf("thermostat %s, a reading every %d min\n", THERMOSTAT_VERSION, INTERVAL);
        return 0;
    }
    if (!read_options(argc, argv, &o)) {
        fprintf(stderr, "Usage: thermostat [-f FILE] [-j FILE] [-t \"YYYY-MM-DD HH:MM\"]\n"
                        "       thermostat --version\n");
        return WRONG_USE;
    }

    struct session session = {
        .thermostat = &t, .settings_file = o.settings, .journal_file = o.journal,
        .start = o.start
    };

    printf("THERMOSTAT 7\n");
    commands_print_time(&session);
    if (!load(o.settings, &t.settings)) {
        return FAILED;
    }
    commands_run(&session);
    printf("Goodbye.\n");
    return 0;
}
