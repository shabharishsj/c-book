#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "app.h"
#include "board.h"

/* A board that consists only of variables. */
static char out[4000];
static size_t out_length;
static const char *in = "";
static uint32_t now;
static bool heating;
static struct settings kept;
static bool any_kept;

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

void board_heating(bool on)
{
    heating = on;
}

void board_keep(const void *data, size_t size)
{
    assert(size == sizeof kept);
    memcpy(&kept, data, size);
    any_kept = true;
}

bool board_kept(void *data, size_t size)
{
    assert(size == sizeof kept);
    memcpy(data, &kept, size);
    return any_kept;
}

void board_restart(void)
{
}

/* Types the text, and checks the complete answer. */
static void expect(struct app *a, const char *text, const char *answer)
{
    in = text;
    out_length = 0;
    out[0] = '\0';
    while (app_round(a)) {
        /* until there is nothing left to do */
    }
    if (strcmp(out, answer) != 0) {
        printf("typed:    %s\nexpected: %s\ngot:      %s\n", text, answer, out);
    }
    assert(strcmp(out, answer) == 0);
}

static void test_lines(void)
{
    struct app a;

    any_kept = false;
    app_start(&a);
    expect(&a, "tarx\bget 21.5\r\n", "ok\n");
    assert(a.thermostat.settings.target == 215);
    expect(&a, "target 4.9\n", "not possible\n");
    expect(&a, "target 21.55\n", "not possible\n");
    expect(&a, "target\n", "not possible\n");
    expect(&a, "\b\b\x7f\n\n", "");
    expect(&a, "0123456789012345678901234567890123456789x\n", "too long\n");
    expect(&a, "mode off\n", "ok\n");
}

static void test_time(void)
{
    struct app a;

    any_kept = false;
    now = 0u - MINUTE_MS;                       /* overflows after one minute */
    app_start(&a);
    expect(&a, "", "");
    now += MINUTE_MS;
    expect(&a, "", "minute 1: heating on at 18.0\n");
    assert(heating);
    now += 12 * MINUTE_MS;                      /* nobody looked for so long */
    expect(&a, "", "");
    assert(a.thermostat.elapsed == 13);
    now += MINUTE_MS;
    expect(&a, "", "minute 14: heating off at 20.6\n");
    assert(!heating);
}

static void test_restart(void)
{
    struct app a;

    any_kept = false;
    app_start(&a);
    expect(&a, "mode frost\nrestart\n",
           "ok\nTHERMOSTAT 11\nSettings kept: target 20.0, mode frost\n");
    kept.target = 9999;                         /* damaged: do not believe it */
    app_start(&a);
    assert(a.thermostat.settings.target == START_TARGET);
}

int main(void)
{
    test_lines();
    test_time();
    test_restart();
    printf("all tests passed\n");
    return 0;
}
