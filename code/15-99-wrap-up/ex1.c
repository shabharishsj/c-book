#include <errno.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "commands.h"
#include "device.h"
#include "log.h"
#include "moment.h"
#include "server.h"
#include "storage.h"

/* The build system knows the version. Without one, nobody does. */
#ifndef THERMOSTAT_VERSION
#define THERMOSTAT_VERSION "unknown"
#endif

enum { FAILED = 1, WRONG_USE = 2, MINUTE_MS = 60000 };

struct options {
    const char *settings;
    const char *journal;
    const char *log;                            /* NULL: no log */
    time_t start;
    int port;                                   /* 0: no network */
    int minute_ms;                              /* real time for a minute */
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

/* A whole number from 1 to largest. */
static bool parse_number(const char *text, int largest, int *number)
{
    char *end = NULL;
    long n = strtol(text, &end, 10);

    if (end == text || *end != '\0' || n < 1 || n > largest) {
        return false;
    }
    *number = (int)n;
    return true;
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
        } else if (strcmp(argv[i], "-l") == 0) {
            o->log = argv[i + 1];
        } else if (strcmp(argv[i], "-p") == 0) {
            if (!parse_number(argv[i + 1], 65535, &o->port)) {
                return false;
            }
        } else if (strcmp(argv[i], "-s") == 0) {
            if (!parse_number(argv[i + 1], MINUTE_MS, &o->minute_ms)) {
                return false;
            }
        } else if (strcmp(argv[i], "-t") != 0 || !moment_parse(argv[i + 1], &o->start)) {
            return false;
        }
    }
    return true;
}

/* false if the program should not go on with this file. */
static bool load(const char *name, struct settings *s)
{
    const char *reason = "";

    switch (storage_load(name, s)) {
    case STORAGE_OK:
        log_info("%s: target %d, mode %s", name, s->target, mode_name(s->mode));
        printf("Settings from %s.\n", name);
        return true;
    case STORAGE_MISSING:
        log_info("%s does not exist yet", name);
        printf("No settings yet.\n");
        return true;
    case STORAGE_DAMAGED:
        log_warn("%s is damaged: now target %d, mode %s", name, s->target,
                 mode_name(s->mode));
        complain("%s is damaged, some start values are used", name);
        return true;
    case STORAGE_NEWER:
        log_error("%s belongs to a newer version", name);
        complain("%s belongs to a newer version", name);
        return false;
    case STORAGE_FAILED:
        reason = strerror(errno);
        log_error("%s: %s", name, reason);
        complain("%s: %s", name, reason);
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
        .settings = "thermostat.conf", .journal = "thermostat.log", .start = time(NULL),
        .minute_ms = MINUTE_MS
    };

    if (from_environment != NULL && from_environment[0] != '\0') {
        o.settings = from_environment;
    }
    if (argc == 2 && strcmp(argv[1], "--version") == 0) {
        printf("thermostat %s, a reading every %d min\n", THERMOSTAT_VERSION, INTERVAL);
        return 0;
    }
    if (!read_options(argc, argv, &o)) {
        fprintf(stderr, "Usage: thermostat [-f FILE] [-j FILE] [-l FILE] [-t \"YYYY-MM-DD HH:MM\"]\n"
                        "                  [-p PORT] [-s MILLISECONDS]\n"
                        "       thermostat --version\n");
        return WRONG_USE;
    }

    FILE *log = NULL;

    if (o.log != NULL) {
        log = fopen(o.log, "a");
        if (log == NULL) {
            complain("%s: %s", o.log, strerror(errno));
            return FAILED;
        }
        log_set_output(log);
        log_set_level(LOG_DEBUG);
    }
    log_info("version %s, a reading every %d min", THERMOSTAT_VERSION, INTERVAL);

    struct session session = {
        .thermostat = &t, .settings_file = o.settings, .journal_file = o.journal,
        .start = o.start, .quiet = o.port != 0
    };

    printf("THERMOSTAT 10\n");
    commands_print_time(&session);

    int result = FAILED;

    if (load(o.settings, &t.settings)) {
        if (o.port == 0) {
            commands_run(&session);
            result = 0;
        } else {
            printf("Waiting on port %d.\n", o.port);
            fflush(stdout);
            if (server_run(&session, (uint16_t)o.port, o.minute_ms)) {
                result = 0;
            } else {
                complain("port %d: %s", o.port, strerror(errno));
            }
        }
        if (result == 0) {
            printf("Goodbye.\n");
        }
    }
    log_info("end after %d simulated minutes", t.elapsed);
    log_set_output(NULL);
    if (log != NULL) {
        fclose(log);
    }
    return result;
}
