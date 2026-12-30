#include <math.h>
#include <stdlib.h>
#include "check.h"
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

    CHECK(moment_parse(text, &when));
    return when;
}

/* A temporary file with this content, ready for reading. */
static FILE *file_with(const char *text)
{
    FILE *file = tmpfile();

    if (file == NULL) {
        perror("tmpfile");
        exit(EXIT_FAILURE);                     /* without it, no test makes sense */
    }
    fputs(text, file);
    rewind(file);
    return file;
}

static void test_moment(void)
{
    char text[40] = "";
    time_t when = 7;

    moment_format(text, sizeof text, "%Y-%m-%d %H:%M", at("2028-02-29 23:59"));
    CHECK(strcmp(text, "2028-02-29 23:59") == 0);
    CHECK_INT(600, at("2027-01-01 00:00") - at("2026-12-31 23:50"));
    CHECK_INT(6, moment_hour(at("2027-01-15 07:00") - 60));

    CHECK(!moment_parse("2027-02-29 10:00", &when));
    CHECK(!moment_parse("2027-01-15 24:00", &when));
    CHECK(!moment_parse("2027-01-15", &when));
    CHECK(!moment_parse("2027-01-15 10:00 or so", &when));
    CHECK_INT(7, when);
}

static void test_journal(void)
{
    struct journal j = {0};
    char text[300] = "";

    snprintf(text, sizeof text,
             "1800000000 200 0\n1800000600 -15 %d\n1800001200 20\nnonsense\n"
             "1800001200 200 %d\n-5 200 0\n1800001200 200 1 more\n1800001200 201 1",
             INTERVAL, INTERVAL + 1);

    FILE *file = file_with(text);

    CHECK(journal_read(file, &j));
    fclose(file);
    CHECK_INT(3, j.count);
    CHECK_INT(5, j.skipped);
    if (j.count == 3) {
        CHECK_INT(-15, j.list[1].room);
        CHECK_INT(INTERVAL, j.list[1].minutes_on);
        CHECK_INT(1800001200, j.list[2].when);
        CHECK_INT(201, j.list[2].room);
    }
    journal_free(&j);
    CHECK(j.list == NULL && j.count == 0);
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

    CHECK(report_make(list, 4, &r));
    CHECK(near(r.average, 21.0) && near(r.median, 20.5));
    CHECK(near(r.spread, sqrt(1.5)));
    CHECK(r.first == list[1].when && r.last == list[3].when);
    CHECK(r.lowest.when == list[1].when && r.highest.room == 230);
    CHECK(near(r.heating, 25.0 / (4.0 * INTERVAL)));
    CHECK_INT(6, r.busiest_hour);
    CHECK_INT(20, r.busiest_minutes);

    CHECK(report_make(list, 1, &r));
    CHECK(near(r.median, 23.0) && near(r.spread, 0.0));
    CHECK(!report_make(list, 0, &r));
}

/* Lets storage_read read this text. */
static enum storage_result read_text(const char *text, struct settings *s)
{
    FILE *file = file_with(text);
    enum storage_result result = storage_read(file, s);

    fclose(file);
    return result;
}

static void test_reading(void)
{
    struct settings s = {.target = START_TARGET, .mode = MODE_AUTO};

    CHECK_INT(STORAGE_OK, read_text("version = 1\ntarget = 21.5\nmode = frost\n", &s));
    CHECK_INT(215, s.target);
    CHECK_INT(MODE_FROST, s.mode);

    /* comments, empty lines, other spaces, a key that nobody knows */
    CHECK_INT(STORAGE_OK, read_text("# hello\n\nversion=1\nfan = 3\ntarget=18\n", &s));
    CHECK_INT(180, s.target);
    CHECK_INT(MODE_FROST, s.mode);

    /* wrong values change nothing, the good line still counts */
    CHECK_INT(STORAGE_DAMAGED, read_text("version = 1\ntarget = 500\nmode = off\n", &s));
    CHECK_INT(180, s.target);
    CHECK_INT(MODE_OFF, s.mode);
    CHECK_INT(STORAGE_DAMAGED, read_text("version = 1\ntarget = nan\n", &s));
    CHECK_INT(STORAGE_DAMAGED, read_text("version = 1\ntarget = 21,5\n", &s));
    CHECK_INT(STORAGE_DAMAGED, read_text("version = 1\nnonsense\n", &s));
    CHECK_INT(STORAGE_DAMAGED, read_text("", &s));
    CHECK_INT(180, s.target);

    /* from the future: hands off */
    CHECK_INT(STORAGE_NEWER, read_text("version = 2\ntarget = 25\n", &s));
    CHECK_INT(180, s.target);
}

static void test_there_and_back(void)
{
    for (int target = TARGET_MIN; target <= TARGET_MAX; target++) {
        struct settings original = {.target = target, .mode = (enum mode)(target % MODE_COUNT)};
        struct settings back = {.target = START_TARGET};
        FILE *file = file_with("");

        CHECK(storage_write(file, &original));
        rewind(file);
        CHECK_INT(STORAGE_OK, storage_read(file, &back));
        CHECK_INT(original.target, back.target);
        CHECK_INT(original.mode, back.mode);
        fclose(file);
    }
}

/* ---- new after the hunt ---- */

/* More readings than fit into the first piece of memory, and the second. */
static void test_long_journal(void)
{
    enum { MANY = 1000 };
    struct journal j = {0};
    FILE *file = file_with("");

    for (int i = 0; i < MANY; i++) {
        fprintf(file, "%lld %d 0\n", 1800000000LL + i * 600LL, i % 300);
    }
    rewind(file);
    CHECK(journal_read(file, &j));
    fclose(file);
    CHECK_INT(MANY, j.count);
    if (j.count == MANY) {
        CHECK_INT((MANY - 1) % 300, j.list[MANY - 1].room);
    }
    journal_free(&j);
}

/* A folder can be opened on Linux, but not read. The file must be closed
   all the same. Otherwise, no file is left at some time: there is a limit
   for open files (ulimit -n), and TRIES should be larger than it. */
static void test_unreadable_journal(void)
{
    enum { TRIES = 20000 };
    int loaded = 0;

    for (int i = 0; i < TRIES; i++) {
        struct journal j = {0};

        if (journal_load(".", &j)) {
            loaded++;
        }
        journal_free(&j);
    }
    CHECK_INT(0, loaded);

    FILE *file = tmpfile();

    CHECK(file != NULL);
    if (file != NULL) {
        fclose(file);
    }
}

/* The last hour of the day counts like all others. */
static void test_late_evening(void)
{
    const struct reading list[] = {
        {at("2027-01-15 12:10"), 200, 2},
        {at("2027-01-15 23:30"), 200, 9}
    };
    struct report r = {0};

    CHECK(report_make(list, 2, &r));
    CHECK_INT(23, r.busiest_hour);
    CHECK_INT(9, r.busiest_minutes);
}

/* Words that are longer than the room for them. */
static void test_long_words(void)
{
    struct settings s = {.target = START_TARGET, .mode = MODE_AUTO};

    CHECK_INT(STORAGE_DAMAGED,
              read_text("version = 1\n"
                        "targettargettargettargettargettarget = 22\n", &s));
    CHECK_INT(STORAGE_DAMAGED,
              read_text("version = 1\n"
                        "target = 22.0000000000000000000000000000000000\n", &s));
    CHECK_INT(START_TARGET, s.target);
}

int main(void)
{
    test_moment();
    test_journal();
    test_report();
    test_reading();
    test_there_and_back();
    test_long_journal();
    test_late_evening();
    test_long_words();
    test_unreadable_journal();
    return check_result("data");
}
