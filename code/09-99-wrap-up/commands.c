#include <errno.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include "commands.h"
#include "storage.h"

enum { WORD = 10, MAX_MINUTES = 600 };

/* What every command gets. */
struct session {
    struct thermostat *thermostat;
    const char *file_name;
};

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

static void print_history(const struct history *h, int elapsed)
{
    int count = history_count(h);

    for (int i = 0; i < count; i++) {
        int number = h->stored - count + i;         /* counted from the start */
        int value = history_get(h, i);

        printf("%4d min ago ", elapsed - (number + 1) * INTERVAL);
        print_tenths("", value);
        printf(" ");
        for (int k = 0; k < value / 10; k++) {
            printf("#");
        }
        printf("\n");
    }

    struct summary s = history_summary(h);

    print_tenths("lowest ", s.lowest);
    print_tenths(", highest ", s.highest);
    print_tenths(", average ", s.average);
    printf("\n");
}

static void save(const struct session *s)
{
    if (storage_save(s->file_name, &s->thermostat->settings)) {
        printf("Saved.\n");
    } else {
        printf("Not saved: %s\n", strerror(errno));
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
                save(s);
                return true;
            }
        }
    }
    printf("Not possible.\n");
    return true;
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
        int before = t->room;

        if (thermostat_tick(t) & EVENT_SWITCHED) {
            printf("minute %d: heating %s", minute, t->heating ? "on" : "off");
            print_tenths(" at ", before);
            printf("\n");
        }
    }
    print_status(t);
    return true;
}

static bool run_history(struct session *s)
{
    const struct thermostat *t = s->thermostat;

    if (history_count(&t->history) == 0) {
        printf("No readings yet.\n");
    } else {
        print_history(&t->history, t->elapsed);
    }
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
    {"history", "show the last two hours", run_history},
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

void commands_run(struct thermostat *t, const char *file_name)
{
    struct session session = {.thermostat = t, .file_name = file_name};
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
            running = command->run(&session);
        } else {
            printf("Unknown command.\n");
        }
        skip_line();
    }
}
