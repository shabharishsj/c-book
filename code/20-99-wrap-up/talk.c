#include <string.h>
#include "post.h"
#include "print.h"
#include "talk.h"

/* The build can pass its own, for example the Git commit. */
#ifndef FIRMWARE_VERSION
#define FIRMWARE_VERSION "15"
#endif

enum { ENTER = 13, NEW_LINE = 10, BACKSPACE = 8, DELETE = 127 };

struct command {
    const char *name;
    void (*run)(const char *rest);
};

static void ask(enum kind kind, int value)
{
    if (!post_send(BOX_CONTROL, &(struct message){.kind = kind, .as.value = value})) {
        print("busy, please try again\n");
    }
}

static void status(const char *rest)
{
    (void)rest;
    ask(ASK_STATUS, 0);
}

static void recent(const char *rest)
{
    (void)rest;
    ask(ASK_RECENT, 0);
}

static void restart(const char *rest)
{
    (void)rest;
    ask(ASK_RESTART, 0);
}

static void unlock(const char *rest)
{
    (void)rest;
    ask(ASK_UNLOCK, 0);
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

static void target(const char *rest)
{
    ask(SET_TARGET, parse_tenths(rest));        /* the control refuses -1 */
}

static void mode(const char *rest)
{
    for (int m = 0; m < MODE_COUNT; m++) {
        if (strcmp(rest, mode_name((enum mode)m)) == 0) {
            ask(SET_MODE, m);
            return;
        }
    }
    print("not possible\n");
}

static void version(const char *rest)
{
    (void)rest;
    print("version %s\n", FIRMWARE_VERSION);
}

static void tasks(const char *rest)
{
    const char *name = NULL;
    unsigned int left = 0;

    (void)rest;
    for (int i = 0; board_task(i, &name, &left); i++) {
        print("%s: %u words of stack never used\n", name, left);
    }
    if (name == NULL) {
        print("no tasks here\n");
    }
}

#ifdef EXPERIMENT
/* Only for trying out. Never in a real device. */
static void hang(const char *rest)
{
    (void)rest;
    for (;;) {
        /* the watchdog should help us */
    }
}

static void crash(const char *rest)
{
    (void)rest;
    *(volatile uint32_t *)0x60000000 = 1;       /* there is nothing */
}

static void busy(const char *rest)
{
    uint32_t start = board_ms();

    (void)rest;
    while (board_ms() - start < 300) {
        /* plays a long calculation */
    }
    print("finished\n");
}
#endif

static const struct command commands[] = {
    {"status", status}, {"target", target}, {"mode", mode}, {"recent", recent},
    {"restart", restart}, {"unlock", unlock}, {"tasks", tasks},
    {"version", version},
#ifdef EXPERIMENT
    {"hang", hang}, {"crash", crash}, {"busy", busy},
#endif
};

static void execute(char *line)
{
    char *rest = line + strcspn(line, " ");

    if (line[0] == '\0') {
        return;
    }
    if (*rest == ' ') {
        *rest = '\0';
        rest++;
    }
    for (size_t i = 0; i < sizeof commands / sizeof commands[0]; i++) {
        if (strcmp(line, commands[i].name) == 0) {
            commands[i].run(rest);
            return;
        }
    }
    print("status, target N, mode auto|frost|off, recent, restart, unlock, tasks, version\n");
}

static void take(struct talk *t, char c)
{
    board_echo(c);
    if (c == ENTER || c == NEW_LINE) {
        t->line[t->length] = '\0';
        t->length = 0;
        if (t->too_long) {
            t->too_long = false;
            print("too long\n");
        } else {
            execute(t->line);
        }
    } else if (c == BACKSPACE || c == DELETE) {
        t->length -= t->length > 0;
    } else if (c < ' ') {
        return;
    } else if (t->length == TALK_LINE) {
        t->too_long = true;
    } else {
        t->line[t->length] = c;
        t->length++;
    }
}

static void show_status(const struct message *m)
{
    if (m->as.status.room_known) {
        print("room %T", m->as.status.room);
    } else {
        print("room unknown");
    }
    print(", target %T, mode %s, heater %s", m->as.status.settings.target,
          mode_name(m->as.status.settings.mode), heater_name(m->as.status.heater));
    if (m->as.status.no_effect) {
        print(" (NO EFFECT)");
    }
    print(", control at most %u ms late", (unsigned int)m->as.status.late);
    if (post_lost() > 0) {
        print(", %u messages lost", post_lost());
    }
    print("\n");
}

static void show_recent(const struct message *m)
{
    int count = m->as.recent.count;

    if (count == 0) {
        print("no readings yet\n");
        return;
    }
    for (int i = 0; i < RECENT && i < count; i++) {
        print("%T ", m->as.recent.last[i]);
    }
    print("(%d readings, average %T)\n", count, m->as.recent.average);
}

void talk_start(struct talk *t, struct board_past past, const struct settings *saved,
                bool safe_mode)
{
    *t = (struct talk){0};
    print("THERMOSTAT 15\n");
    if (past.cause == CAUSE_WATCHDOG) {
        print("restarted by the watchdog\n");
    } else if (past.cause == CAUSE_CRASH) {
        print("restarted after a crash at %x\n", past.pc);
    }
    if (safe_mode) {
        print("SAFE MODE: %u restarts in a row, no heating\n", past.in_a_row);
    }
    if (saved != NULL) {
        print("Settings: target %T, mode %s\n", saved->target, mode_name(saved->mode));
    }
}

bool talk_round(struct talk *t, uint32_t wait_ms)
{
    struct message m;

    if (!post_receive(BOX_TALK, &m, wait_ms)) {
        return false;
    }
    switch (m.kind) {
    case CHARACTER:
        take(t, (char)m.as.value);
        break;
    case OK:
        print("ok\n");
        break;
    case NOT_POSSIBLE:
        print("not possible\n");
        break;
    case NOT_LOCKED:
        print("not locked\n");
        break;
    case SAVED:
        print("saved\n");
        break;
    case NOT_SAVED:
        print("not saved: no memory\n");
        break;
    case NEWS_STATUS:
        show_status(&m);
        break;
    case NEWS_RECENT:
        show_recent(&m);
        break;
    case NEWS_HEATING:
        print("minute %d: heating %s at %T\n", m.as.event.minute,
              m.as.event.kind == EVENT_HEATING_ON ? "on" : "off", m.as.event.room);
        break;
    case NEWS_HEATER:
        print("heater %s\n", heater_name((enum heater_state)m.as.value));
        break;
    case NEWS_THERMOMETER:
        print(m.as.value ? "thermometer found\n" : "no thermometer: heating off\n");
        break;
    case NEWS_TARGET:
        print("target %T\n", m.as.value);
        break;
    case NEWS_NO_EFFECT:
        print("NO EFFECT: the room does not get warmer. Heating off until unlock\n");
        break;
    default:
        break;                                  /* not for us */
    }
    return true;
}
