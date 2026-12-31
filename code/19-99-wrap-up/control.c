#include "board.h"
#include "control.h"
#include "post.h"

enum { BUTTON_STEP = 5, QUIET_MS = 5000 };

/* All times of the burner become shorter together with the minute. */
#define SECONDS(n) ((uint32_t)(n) * MINUTE_MS / 60)

static void tell(enum kind kind, int value)
{
    post_send(BOX_TALK, &(struct message){.kind = kind, .as.value = value});
}

static void changed(struct control *c, uint32_t now)
{
    c->unsaved = true;
    c->last_change = now;
}

static void show_heater(struct control *c)
{
    struct heater_output out = heater_output(c->heater.state);

    board_burner(out.fan, out.valve, out.spark);
    tell(NEWS_HEATER, (int)c->heater.state);
}

static void one_minute(struct control *c)
{
    struct event e;
    int room = 0;
    bool ok = board_temperature(&room);

    if (ok != c->sensor_ok) {
        tell(NEWS_THERMOMETER, ok);
    }
    c->sensor_ok = ok;
    if (!ok) {
        c->thermostat.heating = false;          /* never heat blindly */
        return;
    }
    thermostat_step(&c->thermostat, room);
    while (thermostat_next_event(&c->thermostat, &e)) {
        if (e.kind != EVENT_READING) {
            post_send(BOX_TALK, &(struct message){.kind = NEWS_HEATING, .as.event = e});
        }
    }
}

static void press(struct control *c, int step, uint32_t now)
{
    struct settings *s = &c->thermostat.settings;

    if (settings_set_target(s, (s->target + step) / 10.0)) {
        changed(c, now);
    }
    tell(NEWS_TARGET, s->target);
}

void control_start(struct control *c, struct settings settings, bool safe_mode, uint32_t now)
{
    *c = (struct control){
        .thermostat = {.settings = settings},
        .heater = {
            .since = now,
            .limits = {
                [HEATER_PURGE] = SECONDS(5),
                [HEATER_IGNITION] = SECONDS(4),
                [HEATER_COOLDOWN] = SECONDS(20)
            }
        },
        .safe_mode = safe_mode,
        .last_ms = now,
        .last_minute = now
    };
    board_burner(false, false, false);
    c->sensor_ok = board_temperature(&c->thermostat.room);
    if (!c->sensor_ok) {
        tell(NEWS_THERMOMETER, 0);
    }
}

void control_step(struct control *c, uint32_t now)
{
    bool wanted = c->thermostat.heating && !c->safe_mode;
    uint32_t late = now - c->last_ms - 1;       /* 0 if we come every millisecond */

    if (now == c->last_ms) {
        return;
    }
    c->late = late > c->late ? late : c->late;
    c->last_ms = now;
    if (heater_update(&c->heater, now, wanted, board_flame())) {
        show_heater(c);
    }
    if (button_update(&c->warmer, board_button(BUTTON_WARMER)) == BUTTON_PRESSED) {
        press(c, BUTTON_STEP, now);
    }
    if (button_update(&c->colder, board_button(BUTTON_COLDER)) == BUTTON_PRESSED) {
        press(c, -BUTTON_STEP, now);
    }
    if (now - c->last_minute >= MINUTE_MS) {
        c->last_minute += MINUTE_MS;
        one_minute(c);
    }
    if (c->unsaved && now - c->last_change >= QUIET_MS) {
        /* If the box is full, we try again in the next millisecond. */
        c->unsaved = !post_send(BOX_SAVER, &(struct message){
            .kind = SAVE, .as.settings = c->thermostat.settings});
    }
}

static void send_status(const struct control *c)
{
    const struct thermostat *t = &c->thermostat;
    struct message m = {.kind = NEWS_STATUS};

    m.as.status.settings = t->settings;
    m.as.status.room = t->room;
    m.as.status.room_known = c->sensor_ok;
    m.as.status.heater = c->heater.state;
    m.as.status.late = c->late;
    post_send(BOX_TALK, &m);
}

static void send_recent(const struct control *c)
{
    const struct history *h = &c->thermostat.history;
    struct message m = {.kind = NEWS_RECENT};
    int count = history_count(h);

    m.as.recent.count = count;
    if (count > 0) {
        m.as.recent.average = history_summary(h).average;
    }
    for (int i = 0; i < RECENT && i < count; i++) {
        m.as.recent.last[i] = history_get(h, count > RECENT ? count - RECENT + i : i);
    }
    post_send(BOX_TALK, &m);
}

static void execute(struct control *c, const struct message *m, uint32_t now)
{
    struct settings *s = &c->thermostat.settings;

    switch (m->kind) {
    case ASK_STATUS:
        send_status(c);
        break;
    case ASK_RECENT:
        send_recent(c);
        break;
    case ASK_UNLOCK:
        if (c->heater.state == HEATER_LOCKED) {
            heater_unlock(&c->heater, now);
            show_heater(c);
        } else {
            tell(NOT_LOCKED, 0);
        }
        break;
    case ASK_RESTART:
        if (!post_send(BOX_SAVER, &(struct message){
                .kind = SAVE_AND_RESTART, .as.settings = *s})) {
            tell(NOT_POSSIBLE, 0);              /* box full: go on as before */
            break;
        }
        /* The saver is less important, so it runs only after these lines. */
        board_burner(false, false, false);
        c->safe_mode = true;                    /* no gas until the restart */
        c->unsaved = false;
        break;
    case SET_TARGET:
        if (settings_set_target(s, m->as.value / 10.0)) {
            changed(c, now);
            tell(OK, 0);
        } else {
            tell(NOT_POSSIBLE, 0);
        }
        break;
    case SET_MODE:
        s->mode = (enum mode)m->as.value;
        changed(c, now);
        tell(OK, 0);
        break;
    default:
        break;                                  /* not for us */
    }
}

bool control_answer(struct control *c, uint32_t now)
{
    struct message m;
    bool any = false;

    while (post_receive(BOX_CONTROL, &m, 0)) {
        execute(c, &m, now);
        any = true;
    }
    return any;
}
