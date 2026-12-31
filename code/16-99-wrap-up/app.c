#include <string.h>
#include "app.h"
#include "board.h"
#include "print.h"

enum { ENTER = 13, NEW_LINE = 10, BACKSPACE = 8, DELETE = 127, RECENT = 5 };

struct command {
    const char *name;
    void (*run)(struct app *a, const char *rest);
};

static void keep(const struct app *a)
{
    board_keep(&a->thermostat.settings, sizeof a->thermostat.settings);
}

static void status(struct app *a, const char *rest)
{
    const struct thermostat *t = &a->thermostat;

    (void)rest;
    print("room %T, target %T, heating %s, mode %s\n", t->room, t->settings.target,
          t->heating ? "on" : "off", mode_name(t->settings.mode));
}

/* "21" or "21.5" in tenths, or -1. At most two digits before the point. */
static int parse_tenths(const char *text)
{
    int value = 0;
    int digits = 0;

    for (; *text >= '0' && *text <= '9' && digits < 3; text++) {
        value = value * 10 + (*text - '0');
        digits++;
    }
    if (digits < 1 || digits > 2) {
        return -1;
    }
    value *= 10;
    if (*text == '.' && text[1] >= '0' && text[1] <= '9') {
        value += text[1] - '0';
        text += 2;
    }
    return *text == '\0' ? value : -1;
}

static void target(struct app *a, const char *rest)
{
    int tenths = parse_tenths(rest);

    if (tenths == -1 || !settings_set_target(&a->thermostat.settings, tenths / 10.0)) {
        print("not possible\n");
        return;
    }
    keep(a);
    print("ok\n");
}

static void mode(struct app *a, const char *rest)
{
    for (int m = 0; m < MODE_COUNT; m++) {
        if (strcmp(rest, mode_name((enum mode)m)) == 0) {
            a->thermostat.settings.mode = (enum mode)m;
            keep(a);
            print("ok\n");
            return;
        }
    }
    print("not possible\n");
}

static void recent(struct app *a, const char *rest)
{
    const struct history *h = &a->thermostat.history;
    int count = history_count(h);

    (void)rest;
    if (count == 0) {
        print("no readings yet\n");
        return;
    }
    for (int i = count > RECENT ? count - RECENT : 0; i < count; i++) {
        print("%T ", history_get(h, i));
    }

    struct summary s = history_summary(h);

    print("(%d readings, average %T)\n", count, s.average);
}

static void restart(struct app *a, const char *rest)
{
    (void)rest;
    board_restart();
    app_start(a);                       /* only the PC gets here */
}

static const struct command commands[] = {
    {"status", status}, {"target", target}, {"mode", mode},
    {"recent", recent}, {"restart", restart}
};

static void execute(struct app *a)
{
    char *rest = a->line;

    if (a->line[0] == '\0') {
        return;
    }
    while (*rest != '\0' && *rest != ' ') {
        rest++;
    }
    if (*rest == ' ') {
        *rest = '\0';
        rest++;
    }
    for (size_t i = 0; i < sizeof commands / sizeof commands[0]; i++) {
        if (strcmp(a->line, commands[i].name) == 0) {
            commands[i].run(a, rest);
            return;
        }
    }
    print("status, target N, mode auto|frost|off, recent, restart\n");
}

static void take(struct app *a, char c)
{
    if (c == ENTER || c == NEW_LINE) {
        a->line[a->length] = '\0';
        a->length = 0;
        if (a->too_long) {
            a->too_long = false;
            print("too long\n");
        } else {
            execute(a);
        }
    } else if (c == BACKSPACE || c == DELETE) {
        if (a->length > 0) {
            a->length--;
        }
    } else if (c < ' ') {
        return;
    } else if (a->length == APP_LINE) {
        a->too_long = true;
    } else {
        a->line[a->length] = c;
        a->length++;
    }
}

/* Shows what has happened, and switches the heating. */
static void handle_events(struct app *a)
{
    struct event e;

    while (thermostat_next_event(&a->thermostat, &e)) {
        if (e.kind == EVENT_READING) {
            continue;
        }
        print("minute %d: heating %s at %T\n", e.minute,
              e.kind == EVENT_HEATING_ON ? "on" : "off", e.room);
    }
    board_heating(a->thermostat.heating);
}

void app_start(struct app *a)
{
    struct settings kept;

    *a = (struct app){
        .thermostat = {
            .settings = {.target = START_TARGET, .mode = MODE_AUTO},
            .room = START_ROOM
        },
        .last_minute = board_ms()
    };
    print("THERMOSTAT 11\n");
    if (board_kept(&kept, sizeof kept) && kept.mode < MODE_COUNT
        && kept.target >= TARGET_MIN && kept.target <= TARGET_MAX) {
        a->thermostat.settings = kept;
        print("Settings kept: target %T, mode %s\n", kept.target, mode_name(kept.mode));
    }
    board_heating(false);
}

bool app_round(struct app *a)
{
    bool busy = false;
    char c = 0;

    if (board_ms() - a->last_minute >= MINUTE_MS) {
        a->last_minute += MINUTE_MS;
        thermostat_tick(&a->thermostat);
        handle_events(a);
        busy = true;
    }
    if (board_read(&c)) {
        take(a, c);
        busy = true;
    }
    return busy;
}
