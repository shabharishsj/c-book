#include "app.h"

#include "board.h"
#include "print.h"
#include "settings.h"

static bool is_bad(const struct app *a)
{
    const struct samples *s = &a->samples;
    int newest = SAMPLE_MISSING;

    if (a->missing >= MISSING_MAX) {
        return true;
    }
    for (int i = samples_stored(s) - 1; i >= 0 && newest == SAMPLE_MISSING; i--) {
        newest = samples_get(s, i);             /* the last real answer */
    }
    return newest != SAMPLE_MISSING && (newest < LOWER || newest > a->upper);
}

static void measure(struct app *a)
{
    int tenths = 0;

    if (board_temperature(&tenths)) {
        a->missing = 0;
        samples_add(&a->samples, tenths);
    } else {
        a->missing += a->missing < MISSING_MAX;
        samples_add(&a->samples, SAMPLE_MISSING);
    }
}

static void update(struct app *a, uint32_t now_ms, bool acknowledged)
{
    if (alarm_update(&a->alarm, now_ms, is_bad(a), acknowledged)) {
        print("%s\n", alarm_name(a->alarm.state));
        board_outputs(alarm_siren(a->alarm.state), alarm_lamp(a->alarm.state));
    }
}

static void print_sample(int tenths)
{
    if (tenths == SAMPLE_MISSING) {
        print("-");
    } else {
        print("%T", tenths);
    }
}

static void show_status(const struct app *a)
{
    const struct samples *s = &a->samples;
    int count = samples_stored(s);

    print("now ");
    print_sample(count > 0 ? samples_get(s, count - 1) : SAMPLE_MISSING);
    if (s->highest != SAMPLE_MISSING) {
        print(" (%T to %T)", s->lowest, s->highest);
    }
    print(", allowed %T to %T, %s\n", LOWER, a->upper, alarm_name(a->alarm.state));
}

static void show_log(const struct app *a)
{
    int count = samples_stored(&a->samples);

    for (int i = 0; i < count; i++) {
        print_sample(samples_get(&a->samples, i));
        print(i + 1 < count ? " " : "\n");
    }
}

static void set_upper(struct app *a, int tenths)
{
    if (tenths < UPPER_MIN || tenths > UPPER_MAX) {
        print("refused: only %T to %T\n", UPPER_MIN, UPPER_MAX);
        return;
    }
    if (!settings_save(tenths)) {
        print("not stored, please try again\n");
        return;
    }
    a->upper = tenths;
    print("stored\n");
}

static void hang(void)
{
#ifdef EXPERIMENT
    for (;;) {
        /* the watchdog should help us */
    }
#endif
}

static void execute(struct app *a, const char *text, uint32_t now_ms)
{
    struct command c = command_parse(text);

    switch (c.kind) {
    case COMMAND_NONE:
        break;
    case COMMAND_STATUS:
        show_status(a);
        break;
    case COMMAND_LOG:
        show_log(a);
        break;
    case COMMAND_ACK:
        update(a, now_ms, true);
        break;
    case COMMAND_MAX:
        set_upper(a, c.value);
        break;
    case COMMAND_HANG:
        hang();
        break;
    case COMMAND_UNKNOWN:
        print("status, log, ack, max N\n");
        break;
    }
}

void app_start(struct app *a, bool by_watchdog, uint32_t now_ms)
{
    *a = (struct app){
        .alarm = {.delay_ms = ALARM_MS, .since_ms = now_ms},
        .upper = settings_load(),
        .last_sample_ms = now_ms
    };
    samples_clear(&a->samples);
    board_outputs(false, false);
    print("FRIDGE GUARD 1.0\n");
    if (by_watchdog) {
        print("restarted by the watchdog\n");
    }
    measure(a);
}

bool app_step(struct app *a, uint32_t now_ms)
{
    char c = '\0';
    bool busy = false;

    if (now_ms - a->last_sample_ms >= SAMPLE_MS) {
        a->last_sample_ms += SAMPLE_MS;
        measure(a);
        busy = true;
    }
    update(a, now_ms, false);
    if (board_read(&c)) {
        if (line_add(&a->line, c)) {
            execute(a, a->line.text, now_ms);
        }
        busy = true;
    }
    return busy;
}
