#include <errno.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include "commands.h"
#include "journal.h"
#include "log.h"
#include "moment.h"
#include "report.h"
#include "storage.h"

enum { WORD = 10, MAX_MINUTES = 600, TEXT = 60, SHOWN = 12 };

struct command {
    const char *name;
    const char *help;
    bool (*run)(struct session *s);             /* false: end the program */
};

/* Is start the beginning of text? An empty start does not count. */
static bool shortens(const char *start, const char *text)
{
    if (*start == '\0') {
        return false;
    }
    while (*start != '\0') {
        if (*start != *text) {
            return false;
        }
        start++;
        text++;
    }
    return true;
}

static void print_tenths(const char *label, int tenths)
{
    printf("%s%d.%d", label, tenths / 10, tenths % 10);
}

static void print_status(const struct thermostat *t)
{
    print_tenths("Room ", t->room);
    print_tenths(", target ", t->settings.target);
    printf(", heating %s, %d min in total, mode %s\n",
           t->heating ? "on" : "off", t->minutes_on, mode_name(t->settings.mode));
}

/* What the simulated clock shows after so many minutes. */
static time_t after(const struct session *s, int minutes)
{
    return s->start + (time_t)minutes * 60;
}

static void print_clock(time_t when)
{
    char text[TEXT] = "";

    moment_format(text, sizeof text, "%H:%M", when);
    printf("%s ", text);
}

void commands_print_time(const struct session *s)
{
    char text[TEXT] = "";

    moment_format(text, sizeof text, "%A, %d %B %Y, %H:%M",
                  after(s, s->thermostat->elapsed));
    printf("It is %s.\n", text);
}

/* Shows the last SHOWN readings. The summary is about all that are kept. */
static void print_history(const struct session *s)
{
    const struct history *h = &s->thermostat->history;
    int count = history_count(h);

    for (int i = count > SHOWN ? count - SHOWN : 0; i < count; i++) {
        int number = (int)history_total(h) - count + i;     /* counted from the start */
        int value = history_get(h, i);

        print_clock(after(s, (number + 1) * INTERVAL));
        print_tenths("", value);
        printf(" ");
        for (int k = 0; k < value / 10; k++) {
            printf("#");
        }
        printf("\n");
    }

    struct summary sum = history_summary(h);

    printf("%d readings: ", count);
    print_tenths("lowest ", sum.lowest);
    print_tenths(", highest ", sum.highest);
    print_tenths(", average ", sum.average);
    printf("\n");
}

static void save(const struct session *s)
{
    const struct settings *now = &s->thermostat->settings;

    if (storage_save(s->settings_file, now)) {
        log_info("settings saved: target %d, mode %s", now->target, mode_name(now->mode));
        printf("Saved.\n");
    } else {
        const char *reason = strerror(errno);

        log_error("%s not saved: %s", s->settings_file, reason);
        printf("Not saved: %s\n", reason);
    }
}

/* Writes the newest reading into the journal. Complains only once. */
static void write_reading(struct session *s)
{
    const struct thermostat *t = s->thermostat;
    struct reading r = {
        .when = after(s, t->elapsed), .room = t->room,
        .minutes_on = t->minutes_on - s->minutes_written
    };

    s->minutes_written = t->minutes_on;
    if (!journal_append(s->journal_file, &r) && !s->journal_failed) {
        const char *reason = strerror(errno);

        log_error("%s not written: %s", s->journal_file, reason);
        if (!s->quiet) {
            printf("Journal not written: %s\n", reason);
        }
        s->journal_failed = true;
    }
}

/* ---- the commands ---- */

static bool run_help(struct session *s);

static bool run_status(struct session *s)
{
    print_status(s->thermostat);
    return true;
}

static bool run_target(struct session *s)
{
    double wish = 0.0;

    printf("Target (5-30): ");
    if (scanf("%lf", &wish) == 1 && settings_set_target(&s->thermostat->settings, wish)) {
        int target = s->thermostat->settings.target;

        recorder_add(&s->recorder, s->thermostat->elapsed, "target %d.%d",
                     target / 10, target % 10);
        save(s);
    } else {
        printf("Not possible.\n");
    }
    return true;
}

static bool run_mode(struct session *s)
{
    char word[WORD] = "";

    printf("Mode (auto, frost, off): ");
    if (scanf("%9s", word) == 1) {
        for (int i = 0; i < MODE_COUNT; i++) {
            if (shortens(word, mode_name((enum mode)i))) {
                s->thermostat->settings.mode = (enum mode)i;
                recorder_add(&s->recorder, s->thermostat->elapsed, "mode %s",
                             mode_name((enum mode)i));
                save(s);
                return true;
            }
        }
    }
    printf("Not possible.\n");
    return true;
}

void commands_handle_events(struct session *s)
{
    struct thermostat *t = s->thermostat;
    struct event e;

    while (thermostat_next_event(t, &e)) {
        const char *state = e.kind == EVENT_HEATING_ON ? "on" : "off";

        if (e.kind == EVENT_READING) {
            log_debug("minute %d: reading %d, %d min of heating in total",
                      e.minute, e.room, t->minutes_on);
            write_reading(s);
            continue;
        }
        log_info("minute %d: heating %s, room %d, target %d, mode %s", e.minute, state,
                 e.room, t->settings.target, mode_name(t->settings.mode));
        recorder_add(&s->recorder, e.minute, "heating %s at %d.%d", state,
                     e.room / 10, e.room % 10);
        if (s->quiet) {
            continue;
        }
        print_clock(after(s, e.minute));
        printf("heating %s", state);
        print_tenths(" at ", e.room);
        printf("\n");
    }
}

static bool run_wait(struct session *s)
{
    struct thermostat *t = s->thermostat;
    int minutes = 0;

    printf("Minutes (1-%d): ", MAX_MINUTES);
    if (scanf("%d", &minutes) != 1 || minutes < 1 || minutes > MAX_MINUTES) {
        printf("Not possible.\n");
        return true;
    }
    for (int minute = 1; minute <= minutes; minute++) {
        thermostat_tick(t);
        commands_handle_events(s);
    }
    print_status(t);
    return true;
}

static bool run_history(struct session *s)
{
    if (history_count(&s->thermostat->history) == 0) {
        printf("No readings yet.\n");
    } else {
        print_history(s);
    }
    return true;
}

static bool run_recent(struct session *s)
{
    const struct recorder *r = &s->recorder;

    if (recorder_count(r) == 0) {
        printf("Nothing has happened yet.\n");
    }
    if (r->ring.lost > 0) {
        printf("(%u older notes are gone)\n", r->ring.lost);
    }
    for (int i = 0; i < recorder_count(r); i++) {
        const struct note *n = recorder_get(r, i);

        print_clock(after(s, n->minute));
        printf("%s\n", n->text);
    }
    return true;
}

static bool run_time(struct session *s)
{
    commands_print_time(s);
    return true;
}

static bool run_report(struct session *s)
{
    struct journal j = {0};
    struct report r = {0};

    if (!journal_load(s->journal_file, &j)) {
        printf("No report: %s\n", strerror(errno));
    } else {
        if (j.skipped > 0) {
            printf("(%d lines skipped)\n", j.skipped);
        }
        if (j.count == 0) {
            printf("No readings yet.\n");
        } else if (report_make(j.list, j.count, &r)) {
            report_print(&r);
        } else {
            printf("Not enough memory.\n");
        }
    }
    journal_free(&j);
    return true;
}

static bool run_quit(struct session *s)
{
    (void)s;
    return false;
}

static const struct command commands[] = {
    {"status", "show the room and the heating", run_status},
    {"target", "choose the temperature", run_target},
    {"mode", "auto, frost or off", run_mode},
    {"wait", "let some minutes pass", run_wait},
    {"history", "show the last readings", run_history},
    {"report", "statistics from the journal", run_report},
    {"recent", "what has happened lately?", run_recent},
    {"time", "what time is it?", run_time},
    {"help", "show this list", run_help},
    {"quit", "end the program", run_quit}
};

enum { COMMANDS = sizeof commands / sizeof commands[0] };

static bool run_help(struct session *s)
{
    (void)s;
    for (int i = 0; i < COMMANDS; i++) {
        printf("%-8s %s\n", commands[i].name, commands[i].help);
    }
    return true;
}

/* NULL if there is no such command. */
static const struct command *find_command(const char *word)
{
    for (int i = 0; i < COMMANDS; i++) {
        if (shortens(word, commands[i].name)) {
            return &commands[i];
        }
    }
    return NULL;
}

/* ---- the menu ---- */

static void skip_line(void)
{
    int c = getchar();

    while (c != '\n' && c != EOF) {
        c = getchar();
    }
}

void commands_run(struct session *s)
{
    char word[WORD] = "";
    bool running = true;

    printf("Type help for a list of commands.\n");
    while (running) {
        printf("> ");
        if (scanf("%9s", word) != 1) {
            break;
        }

        const struct command *command = find_command(word);

        if (command != NULL) {
            running = command->run(s);
        } else {
            log_warn("unknown command '%s'", word);
            printf("Unknown command.\n");
        }
        skip_line();
    }
}
