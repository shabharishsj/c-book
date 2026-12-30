#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "journal.h"
#include "moment.h"
#include "report.h"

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
    fputs("1800000000 200 0\n1800000600 -15 10\n", file);
    fputs("1800001200 20\nnonsense\n1800001200 200 11\n-5 200 0\n", file);
    fputs("1800001200 200 5 more\n1800001200 201 5", file);
    rewind(file);
    assert(journal_read(file, &j));
    fclose(file);
    assert(j.count == 3 && j.skipped == 5);
    assert(j.list[1].room == -15 && j.list[1].minutes_on == 10);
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
    assert(near(r.heating, 25.0 / 40.0));
    assert(r.busiest_hour == 6 && r.busiest_minutes == 20);

    assert(report_make(list, 1, &r));
    assert(near(r.median, 23.0) && near(r.spread, 0.0));
    assert(!report_make(list, 0, &r));
}

int main(void)
{
    test_moment();
    test_journal();
    test_report();
    printf("All tests passed.\n");
    return 0;
}
