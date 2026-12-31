/* Tests the control and the saver without tasks: a fake board, and the boxes
   of the PC. */
#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "board.h"
#include "control.h"
#include "keeper.h"
#include "post.h"
#include "saver.h"

static bool valve;
static bool flame_ok;
static int room;
static unsigned char memory[MEMORY_SIZE];
static int writes;
static int restarts;

void board_burner(bool fan, bool v, bool spark)
{
    assert(fan || !v);                          /* never gas without the fan */
    (void)spark;
    valve = v;
}

bool board_flame(void)
{
    return valve && flame_ok;
}

bool board_button(enum board_button which)
{
    (void)which;
    return false;
}

bool board_temperature(int *tenths)
{
    *tenths = room;
    return true;
}

bool board_memory_read(unsigned int place, void *data, size_t size)
{
    memcpy(data, memory + place, size);
    return true;
}

bool board_memory_write(unsigned int place, const void *data, size_t size)
{
    memcpy(memory + place, data, size);
    writes++;
    return true;
}

void board_restart(void)
{
    restarts++;
}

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

static uint32_t now;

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
    now = 0;
    room = 180;
    flame_ok = true;
    memset(memory, 0xFF, sizeof memory);
    writes = 0;
    restarts = 0;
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
    assert(c.heater.state == HEATER_BURNING && valve && c.late == 0);
    flame_ok = false;
    run(&c, MINUTE_MS);
    assert(c.heater.state == HEATER_LOCKED && !valve);
}

/* Nobody reads the news. The control must go on all the same. */
static void test_full_box(void)
{
    static struct control c;

    begin(&c);
    while (post_send(BOX_TALK, &(struct message){.kind = OK})) {
        /* until it is full */
    }
    run(&c, 2 * MINUTE_MS);
    assert(c.heater.state == HEATER_BURNING && valve);
}

static void test_saving(void)
{
    static struct control c;

    begin(&c);
    post_send(BOX_CONTROL, &(struct message){.kind = SET_TARGET, .as.value = 215});
    run(&c, 4900);
    assert(!saver_round(0));                    /* not yet: perhaps more is coming */
    run(&c, 200);
    assert(saver_round(0) && writes == 1 && !saver_round(0));
    post_send(BOX_SAVER, &(struct message){.kind = SAVE, .as.settings = c.thermostat.settings});
    assert(saver_round(0) && writes == 1);      /* the same again: nothing to write */
}

/* First the valve, then saving, then the restart. */
static void test_restart(void)
{
    static struct control c;
    struct settings s = {0};

    begin(&c);
    run(&c, 2 * MINUTE_MS);
    assert(valve);
    post_send(BOX_CONTROL, &(struct message){.kind = SET_MODE, .as.value = MODE_FROST});
    post_send(BOX_CONTROL, &(struct message){.kind = ASK_RESTART});
    run(&c, 1);
    assert(!valve && restarts == 0);
    run(&c, 100);
    assert(!valve);
    assert(saver_round(0) && restarts == 1);
    assert(keeper_load(&s) && s.mode == MODE_FROST);
}

static void test_late(void)
{
    static struct control c;

    begin(&c);
    run(&c, 10);
    now += 300;                                 /* somebody has held us up */
    control_step(&c, now + 1);
    assert(c.late == 300);
}

int main(void)
{
    test_burner();
    test_full_box();
    test_saving();
    test_restart();
    test_late();
    printf("all tests passed\n");
    return 0;
}
