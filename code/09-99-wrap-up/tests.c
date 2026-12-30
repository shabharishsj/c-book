#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "device.h"
#include "history.h"
#include "storage.h"

/* Lets storage_read read this text. */
static enum storage_result read_text(const char *text, struct settings *s)
{
    FILE *file = tmpfile();

    assert(file != NULL);
    fputs(text, file);
    rewind(file);

    enum storage_result result = storage_read(file, s);

    fclose(file);
    return result;
}

static void test_history(void)
{
    struct history h = {0};

    for (int i = 0; i < HISTORY; i++) {
        history_add(&h, 100 + i);
    }
    assert(history_count(&h) == HISTORY && history_get(&h, 0) == 100);
    history_add(&h, 500);                       /* the oldest is overwritten */
    assert(history_count(&h) == HISTORY && history_get(&h, 0) == 101);
    assert(history_summary(&h).highest == 500);
}

static void test_device(void)
{
    struct thermostat t = {.settings = {.target = START_TARGET}, .room = START_ROOM};

    assert(thermostat_tick(&t) == EVENT_SWITCHED && t.heating);
    for (int i = 0; i < 1000; i++) {
        thermostat_tick(&t);
        assert(t.room >= START_ROOM && t.room <= START_TARGET + HYSTERESIS + WARMING);
    }
    t.settings.mode = MODE_OFF;
    for (int i = 0; i < 1000; i++) {
        thermostat_tick(&t);
    }
    assert(t.room == COLDEST && !t.heating);
}

static void test_reading(void)
{
    struct settings s = {.target = START_TARGET, .mode = MODE_AUTO};

    assert(read_text("version = 1\ntarget = 21.5\nmode = frost\n", &s) == STORAGE_OK);
    assert(s.target == 215 && s.mode == MODE_FROST);

    /* comments, empty lines, other spaces, a key that nobody knows */
    assert(read_text("# hello\n\nversion=1\nfan = 3\ntarget=18\n", &s) == STORAGE_OK);
    assert(s.target == 180 && s.mode == MODE_FROST);

    /* wrong values change nothing, the good line still counts */
    assert(read_text("version = 1\ntarget = 500\nmode = off\n", &s) == STORAGE_DAMAGED);
    assert(s.target == 180 && s.mode == MODE_OFF);
    assert(read_text("version = 1\ntarget = nan\n", &s) == STORAGE_DAMAGED);
    assert(read_text("version = 1\ntarget = 21,5\n", &s) == STORAGE_DAMAGED);
    assert(read_text("version = 1\nnonsense\n", &s) == STORAGE_DAMAGED);
    assert(read_text("", &s) == STORAGE_DAMAGED);
    assert(s.target == 180);

    /* from the future: hands off */
    assert(read_text("version = 2\ntarget = 25\n", &s) == STORAGE_NEWER);
    assert(s.target == 180);
}

/* What was written must come back in the same way, for every possible target. */
static void test_there_and_back(void)
{
    for (int target = TARGET_MIN; target <= TARGET_MAX; target++) {
        struct settings original = {.target = target, .mode = (enum mode)(target % MODE_COUNT)};
        struct settings back = {.target = START_TARGET};
        FILE *file = tmpfile();

        assert(file != NULL);
        assert(storage_write(file, &original));
        rewind(file);
        assert(storage_read(file, &back) == STORAGE_OK);
        assert(back.target == original.target && back.mode == original.mode);
        fclose(file);
    }
}

int main(void)
{
    test_history();
    test_device();
    test_reading();
    test_there_and_back();
    printf("All tests passed.\n");
    return 0;
}
