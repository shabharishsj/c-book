#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "app.h"
#include "board.h"
#include "keeper.h"

/* A board that consists only of variables. */
static char out[4000];
static size_t out_length;
static const char *in = "";
static uint32_t now;
static bool gas;
static uint32_t gas_since;
static bool flame_ok = true;
static int fed;
static bool forgotten;
static bool down[2];
static int room = 180;
static bool thermometer_ok = true;

static unsigned char memory[MEMORY_SIZE];
static bool memory_ok = true;
static size_t fails_after = MEMORY_PAGE;        /* so many bytes still arrive */
static int writes;

uint32_t board_ms(void)
{
    return now;
}

bool board_read(char *c)
{
    if (*in == '\0') {
        return false;
    }
    *c = *in;
    in++;
    return true;
}

void board_write(char c)
{
    assert(out_length + 1 < sizeof out);
    out[out_length] = c;
    out_length++;
    out[out_length] = '\0';
}

void board_burner(bool fan, bool valve, bool spark)
{
    assert(!valve || fan);                      /* never gas without the fan */
    (void)spark;
    if (valve && !gas) {
        gas_since = now;
    }
    gas = valve;
}

bool board_flame(void)
{
    return gas && flame_ok && now - gas_since >= 20;
}

void board_feed(void)
{
    fed++;
}

void board_running_well(void)
{
    forgotten = true;
}

bool board_button(enum board_button which)
{
    return down[which];
}

bool board_temperature(int *tenths)
{
    if (thermometer_ok) {
        *tenths = room;
    }
    return thermometer_ok;
}

bool board_memory_read(unsigned int place, void *data, size_t size)
{
    assert(place + size <= sizeof memory);
    if (memory_ok) {
        memcpy(data, memory + place, size);
    }
    return memory_ok;
}

bool board_memory_write(unsigned int place, const void *data, size_t size)
{
    assert(place % MEMORY_PAGE + size <= MEMORY_PAGE);
    if (memory_ok) {
        memcpy(memory + place, data, size < fails_after ? size : fails_after);
        writes++;
    }
    return memory_ok;
}

void board_restart(void)
{
}

/* Lets so many milliseconds pass, and checks what is printed meanwhile. */
static void expect(struct app *a, uint32_t ms, const char *answer)
{
    out_length = 0;
    out[0] = '\0';
    for (uint32_t i = 0; i <= ms; i++) {
        while (app_round(a)) {
            /* until there is nothing left to do */
        }
        now += i < ms;
    }
    if (strcmp(out, answer) != 0) {
        printf("expected: %s\ngot:      %s\n", answer, out);
    }
    assert(strcmp(out, answer) == 0);
}

static void new_board(struct app *a, struct board_past past)
{
    out_length = 0;
    memset(memory, 0xFF, sizeof memory);
    room = 180;
    thermometer_ok = true;
    memory_ok = true;
    fails_after = MEMORY_PAGE;
    writes = 0;
    flame_ok = true;
    forgotten = false;
    app_start(a, past);
}

static const struct board_past switched_on = {.cause = CAUSE_POWER};

static void test_heating(void)
{
    static struct app a;

    now = 0u - 2 * MINUTE_MS - 500;             /* overflows in the third minute */
    new_board(&a, switched_on);
    expect(&a, MINUTE_MS, "minute 1: heating on at 18.0\n");
    assert(!gas);                               /* first the old gas must go */
    room = 206;
    expect(&a, MINUTE_MS, "heater purging\nheater ignition\nheater burning\n"
                          "minute 2: heating off at 20.6\n");
    room = 194;
    expect(&a, MINUTE_MS, "heater cooling down\nheater off\nminute 3: heating on at 19.4\n");
    assert(!gas);
    thermometer_ok = false;
    expect(&a, MINUTE_MS, "heater purging\nheater ignition\nheater burning\n"
                          "no thermometer: heating off\n");
    expect(&a, 3 * MINUTE_MS, "heater cooling down\nheater off\n");
    assert(!gas);
}

static void test_no_flame(void)
{
    static struct app a;

    new_board(&a, switched_on);
    flame_ok = false;
    expect(&a, MINUTE_MS, "minute 1: heating on at 18.0\n");
    expect(&a, MINUTE_MS, "heater purging\nheater ignition\n"
                          "heater purging\nheater ignition\n"
                          "heater purging\nheater ignition\nheater LOCKED\n");
    flame_ok = true;
    expect(&a, 5 * MINUTE_MS, "");              /* it does not try again by itself */
    assert(!gas);
    in = "unlock\n";
    expect(&a, 50, "heater off\nheater purging\n");
}

/* The main loop runs, but the control does not get its turn. */
static void test_watchdog(void)
{
    static struct app a;

    new_board(&a, switched_on);
    fed = 0;
    now += 1;
    app_round(&a);
    assert(fed == 1);
    a.last_minute = now - 5 * MINUTE_MS;        /* as if it had been forgotten */
    now += 1;
    app_round(&a);
    assert(fed == 1);
}

static void test_past(void)
{
    static struct app a;

    new_board(&a, (struct board_past){.cause = CAUSE_WATCHDOG, .in_a_row = 2});
    assert(strcmp(out, "THERMOSTAT 13\nrestarted by the watchdog\n") == 0);
    new_board(&a, (struct board_past){.cause = CAUSE_CRASH, .in_a_row = 3, .pc = 0x1ba});
    assert(strcmp(out, "THERMOSTAT 13\nrestarted after a crash at 000001ba\n"
                       "SAFE MODE: 3 restarts in a row, no heating\n") == 0);
    expect(&a, MINUTE_MS, "minute 1: heating on at 18.0\n");
    assert(!forgotten);
    expect(&a, 3 * MINUTE_MS, "");              /* wanted, but not allowed */
    assert(!gas && forgotten);
}

static void test_buttons(void)
{
    static struct app a;

    new_board(&a, switched_on);
    room = 200;                                 /* so that no messages disturb */
    down[BUTTON_WARMER] = true;
    expect(&a, 300, "target 20.5\n");           /* held down: counts once */
    down[BUTTON_WARMER] = false;
    expect(&a, 100, "");
    down[BUTTON_COLDER] = true;
    expect(&a, 100, "target 20.0\n");
    down[BUTTON_COLDER] = false;
    expect(&a, 100, "");
}

static void test_saving(void)
{
    static struct app a;
    struct settings s = {0};

    new_board(&a, switched_on);
    room = 200;
    in = "target 21\ntarget 22\ntarget 20.5\n";
    expect(&a, 4900, "ok\nok\nok\n");
    assert(writes == 0);                        /* not quiet for long enough */
    expect(&a, 200, "saved\n");
    assert(writes == 1);
    assert(keeper_load(&s) && s.target == 205);
    memory_ok = false;
    in = "mode frost\n";
    expect(&a, 5100, "ok\nnot saved: no memory\n");
}

/* The power fails after 0 to 7 bytes of an entry. */
static void test_power_failure(void)
{
    static struct app a;

    for (size_t bytes = 0; bytes < MEMORY_PAGE; bytes++) {
        struct settings s = {.target = 210, .mode = MODE_AUTO};

        new_board(&a, switched_on);
        for (int i = 0; i < 40; i++) {          /* once round the memory */
            s.target = 210 + i % 2;
            assert(keeper_save(&s));
        }
        fails_after = bytes;
        s = (struct settings){.target = 0x1234 % 250, .mode = MODE_FROST};
        keeper_save(&s);
        fails_after = MEMORY_PAGE;
        assert(keeper_load(&s) && s.target == 211 && s.mode == MODE_AUTO);
        s.target = 150;
        assert(keeper_save(&s) && keeper_load(&s) && s.target == 150);
    }
}

/* Settings that thermostat 12 has written are still valid. */
static void test_old_entry(void)
{
    static struct app a;
    struct settings s = {0};
    unsigned char old[8] = {7, 0, 0xE1, 0, MODE_FROST, 1};
    unsigned int check = 0x7E57;

    new_board(&a, switched_on);
    for (int i = 0; i < 6; i++) {
        check = check * 31 + old[i];
    }
    old[6] = (unsigned char)check;
    old[7] = (unsigned char)(check >> 8);
    memcpy(memory + 24, old, sizeof old);
    assert(keeper_load(&s) && s.target == 225 && s.mode == MODE_FROST);
    s.target = 230;
    assert(keeper_save(&s));
    assert(memory[32 + 5] == 2 && keeper_load(&s) && s.target == 230);
}

int main(void)
{
    test_heating();
    test_no_flame();
    test_watchdog();
    test_past();
    test_old_entry();
    test_buttons();
    test_saving();
    test_power_failure();
    printf("all tests passed\n");
    return 0;
}
