/* Tests control, guard and saver without tasks, on a played board. */
#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "board-mock.h"
#include "control.h"
#include "keeper.h"
#include "post.h"
#include "saver.h"

static uint32_t now;

/* Takes everything out of a box. Returns how many messages of this kind. */
static int empty(enum box box, enum kind kind)
{
    struct message m;
    int count = 0;

    while (post_receive(box, &m, 0)) {
        count += m.kind == kind;
    }
    return count;
}

static void send(enum kind kind, int value)
{
    assert(post_send(BOX_CONTROL, &(struct message){.kind = kind, .as.value = value}));
}

static void run(struct control *c, uint32_t ms)
{
    for (uint32_t i = 0; i < ms; i++) {
        now++;
        control_step(c, now);
        control_answer(c, now);
    }
}

static void begin(struct control *c)
{
    board_reset();
    now = 0;
    for (int b = 0; b < BOXES; b++) {
        empty((enum box)b, OK);
    }
    control_start(c, (struct settings){.target = 200, .mode = MODE_AUTO}, false, now);
}

static void test_burner(void)
{
    static struct control c;

    begin(&c);
    run(&c, 2 * MINUTE_MS);
    assert(c.heater.state == HEATER_BURNING && board.valve && c.late == 0);
    board.is_gas_off = true;
    run(&c, MINUTE_MS);
    assert(c.heater.state == HEATER_LOCKED && !board.valve);
}

/* Nobody reads the news. The control must go on all the same, and count. */
static void test_full_box(void)
{
    static struct control c;
    unsigned int before;

    begin(&c);
    while (post_send(BOX_TALK, &(struct message){.kind = OK})) {
        /* until it is full */
    }
    before = post_lost();
    run(&c, 2 * MINUTE_MS);
    assert(c.heater.state == HEATER_BURNING && board.valve);
    assert(post_lost() > before);
}

/* One or two missing answers are no reason to switch off. Three are. */
static void test_thermometer(void)
{
    static struct control c;

    begin(&c);
    run(&c, 2 * MINUTE_MS);
    board.is_thermometer_broken = true;
    run(&c, 2 * MINUTE_MS);
    assert(c.heater.state == HEATER_BURNING);
    assert(empty(BOX_TALK, NEWS_THERMOMETER) == 0);
    run(&c, MINUTE_MS + 1);
    assert(!board.valve);
    assert(empty(BOX_TALK, NEWS_THERMOMETER) == 1);
    board.is_thermometer_broken = false;
    run(&c, 2 * MINUTE_MS);
    assert(c.heater.state == HEATER_BURNING);
}

/* The thermometer lies in ice water: 18 degrees for ever. */
static void test_no_effect(void)
{
    static struct control c;
    int news = 0;

    begin(&c);
    for (int minute = 0; minute <= GUARD_MINUTES + 1; minute++) {
        run(&c, MINUTE_MS);
        news += empty(BOX_TALK, NEWS_NO_EFFECT);
    }
    assert(news == 1 && !board.valve);
    send(ASK_UNLOCK, 0);
    run(&c, 2 * MINUTE_MS);
    assert(board.valve);
}

/* An old house: a tenth of a degree every ten minutes is enough. */
static void test_slow_room(void)
{
    static struct control c;

    begin(&c);
    board.room = 100;
    for (int minute = 0; minute < 900; minute++) {
        run(&c, MINUTE_MS);
        board.room += minute % 10 == 9;
        assert(empty(BOX_TALK, NEWS_NO_EFFECT) == 0);
    }
    assert(board.room == 190 && board.valve);
}

static void test_saving(void)
{
    static struct control c;

    begin(&c);
    send(SET_TARGET, 215);
    run(&c, 4900);
    assert(!saver_round(0));                    /* not yet: perhaps more is coming */
    run(&c, 200);
    empty(BOX_TALK, OK);
    board_fail(2, false);                       /* one access fails: try again */
    assert(saver_round(0) && board.memory_writes == 1);
    assert(empty(BOX_TALK, SAVED) == 1);
    board_fail(1, true);                        /* the memory is dead: say so */
    post_send(BOX_SAVER, &(struct message){.kind = SAVE, .as.settings = c.thermostat.settings});
    assert(saver_round(0) && empty(BOX_TALK, NOT_SAVED) == 1);
}

/* First the valve, then saving, then the restart. */
static void test_restart(void)
{
    static struct control c;
    struct settings s = {0};

    begin(&c);
    run(&c, 2 * MINUTE_MS);
    assert(board.valve);
    send(SET_MODE, MODE_FROST);
    send(ASK_RESTART, 0);
    run(&c, 1);
    assert(!board.valve && board.restarts == 0);
    run(&c, 100);
    assert(!board.valve);
    assert(saver_round(0) && board.restarts == 1);
    assert(keeper_load(&s) && s.mode == MODE_FROST);
}

int main(void)
{
    test_burner();
    test_full_box();
    test_thermometer();
    test_no_effect();
    test_slow_room();
    test_saving();
    test_restart();
    printf("all tests passed\n");
    return 0;
}
