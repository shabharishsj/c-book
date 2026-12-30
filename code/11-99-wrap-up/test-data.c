#undef NDEBUG
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "device.h"
#include "journal.h"
#include "moment.h"
#include "report.h"
#include "storage.h"

static bool near(double a, double b)
{
    return fabs(a - b) < 1e-9;
}

static time_t at(const char *text)
{
    time_t when = 0;

    assert(moment_parse(text, &when));
    return when;
}

static void test_moment(void)
{
    char text[40] = "";
    time_t when = 7;

    moment_format(text, sizeof text, "%Y-%m-%d %H:%M", at("2028-02-29 23:59"));
    assert(strcmp(text, "2028-02-29 23:59") == 0);
    assert(at("2027-01-01 00:00") - at("2026-12-31 23:50") == 600);
    assert(moment_hour(at("2027-01-15 07:00") - 60) == 6);

    assert(!moment_parse("2027-02-29 10:00", &when));
    assert(!moment_parse("2027-01-15 24:00", &when));
    assert(!moment_parse("2027-01-15", &when));
    assert(!moment_parse("2027-01-15 10:00 or so", &when));
    assert(when == 7);
}

static void test_journal(void)
{
    struct journal j = {0};
    FILE *file = tmpfile();

    assert(file != NULL);
    fprintf(file, "1800000000 200 0\n1800000600 -15 %d\n", INTERVAL);
    fprintf(file, "1800001200 20\nnonsense\n1800001200 200 %d\n", INTERVAL + 1);
    fputs("-5 200 0\n1800001200 200 1 more\n1800001200 201 1", file);
    rewind(file);
    assert(journal_read(file, &j));
    fclose(file);
    assert(j.count == 3 && j.skipped == 5);
    assert(j.list[1].room == -15 && j.list[1].minutes_on == INTERVAL);
    assert(j.list[2].when == 1800001200 && j.list[2].room == 201);
    journal_free(&j);
    assert(j.list == NULL && j.count == 0);
}

static void test_report(void)
{
    /* not in order, neither the times nor the temperatures */
    const struct reading list[] = {
        {at("2027-01-15 07:10"), 230, 5},
        {at("2027-01-15 06:50"), 200, 10},
        {at("2027-01-15 07:00"), 210, 10},
        {at("2027-01-16 07:20"), 200, 0}
    };
    struct report r = {0};

    assert(report_make(list, 4, &r));
    assert(near(r.average, 21.0) && near(r.median, 20.5));
    assert(near(r.spread, sqrt(1.5)));
    assert(r.first == list[1].when && r.last == list[3].when);
    assert(r.lowest.when == list[1].when && r.highest.room == 230);
    assert(near(r.heating, 25.0 / (4.0 * INTERVAL)));
    assert(r.busiest_hour == 6 && r.busiest_minutes == 20);

    assert(report_make(list, 1, &r));
    assert(near(r.median, 23.0) && near(r.spread, 0.0));
    assert(!report_make(list, 0, &r));
}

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
    test_moment();
    test_journal();
    test_report();
    test_reading();
    test_there_and_back();
    printf("data: all tests passed\n");
    return 0;
}
