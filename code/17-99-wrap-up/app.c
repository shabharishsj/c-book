#include <string.h>
#include "app.h"
#include "board.h"
#include "keeper.h"
#include "print.h"

enum { ENTER = 13, NEW_LINE = 10, BACKSPACE = 8, DELETE = 127, RECENT = 5 };
enum { BUTTON_STEP = 5, QUIET_MS = 5000 };

struct command {
    const char *name;
    void (*run)(struct app *a, const char *rest);
};

/* The settings are different now. They are saved when it has been quiet. */
static void changed(struct app *a)
{
    a->unsaved = true;
    a->last_change = board_ms();
}

static void save(struct app *a)
{
    if (a->unsaved) {
        a->unsaved = false;
        print(keeper_save(&a->thermostat.settings) ? "saved\n" : "not saved: no memory\n");
    }
}

static void status(struct app *a, const char *rest)
{
    const struct thermostat *t = &a->thermostat;

    (void)rest;
    if (a->sensor_ok) {
        print("room %T", t->room);
    } else {
        print("room unknown");
    }
    print(", target %T, heating %s, mode %s\n", t->settings.target, t->heating ? "on" : "off", mode_name(t->settings.mode));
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
    changed(a);
    print("ok\n");
}

static void mode(struct app *a, const char *rest)
{
    for (int m = 0; m < MODE_COUNT; m++) {
        if (strcmp(rest, mode_name((enum mode)m)) == 0) {
            a->thermostat.settings.mode = (enum mode)m;
            changed(a);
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
    save(a);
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

static void one_minute(struct app *a)
{
    int room = 0;
    bool ok = board_temperature(&room);

    if (ok != a->sensor_ok) {
        print(ok ? "thermometer found\n" : "no thermometer: heating off\n");
    }
    a->sensor_ok = ok;
    if (ok) {
        thermostat_step(&a->thermostat, room);
        handle_events(a);
    } else {
        a->thermostat.heating = false;          /* never heat blindly */
        board_heating(false);
    }
}

static void press(struct app *a, int step)
{
    struct settings *s = &a->thermostat.settings;

    if (settings_set_target(s, (s->target + step) / 10.0)) {
        changed(a);
    }
    print("target %T\n", s->target);
}

static void one_millisecond(struct app *a)
{
    if (button_update(&a->warmer, board_button(BUTTON_WARMER)) == BUTTON_PRESSED) {
        press(a, BUTTON_STEP);
    }
    if (button_update(&a->colder, board_button(BUTTON_COLDER)) == BUTTON_PRESSED) {
        press(a, -BUTTON_STEP);
    }
    if (a->unsaved && board_ms() - a->last_change >= QUIET_MS) {
        save(a);
    }
}

void app_start(struct app *a)
{
    uint32_t now = board_ms();
    struct settings *s = &a->thermostat.settings;

    *a = (struct app){
        .thermostat = {.settings = {.target = START_TARGET, .mode = MODE_AUTO}},
        .last_ms = now,
        .last_minute = now
    };
    board_heating(false);
    print("THERMOSTAT 12\n");
    if (keeper_load(s)) {
        print("Settings: target %T, mode %s\n", s->target, mode_name(s->mode));
    }
    a->sensor_ok = board_temperature(&a->thermostat.room);
    if (!a->sensor_ok) {
        print("no thermometer: heating off\n");
    }
}

bool app_round(struct app *a)
{
    uint32_t now = board_ms();
    bool busy = false;
    char c = 0;

    if (now != a->last_ms) {
        a->last_ms = now;
        one_millisecond(a);
        busy = true;
    }
    if (now - a->last_minute >= MINUTE_MS) {
        a->last_minute += MINUTE_MS;
        one_minute(a);
        busy = true;
    }
    if (board_read(&c)) {
        take(a, c);
        busy = true;
    }
    return busy;
}
