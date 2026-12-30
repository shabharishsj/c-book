#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include "device.h"
#include "moment.h"
#include "report.h"

enum { HOURS = 24, TEXT = 40 };

static int compare_doubles(const void *a, const void *b)
{
    const double *x = a;
    const double *y = b;

    return (*x > *y) - (*x < *y);
}

/* Sorts the values. */
static double median_of(double *values, size_t count)
{
    size_t middle = count / 2;

    qsort(values, count, sizeof values[0], compare_doubles);
    if (count % 2 == 1) {
        return values[middle];
    }
    return (values[middle - 1] + values[middle]) / 2.0;
}

static double average_of(const double *values, size_t count)
{
    double total = 0.0;

    for (size_t i = 0; i < count; i++) {
        total += values[i];
    }
    return total / (double)count;
}

static double spread_of(const double *values, size_t count, double average)
{
    double total = 0.0;

    for (size_t i = 0; i < count; i++) {
        double difference = values[i] - average;

        total += difference * difference;
    }
    return sqrt(total / (double)count);
}

static void find_extremes(const struct reading *list, size_t count, struct report *r)
{
    r->first = r->last = list[0].when;
    r->lowest = r->highest = list[0];
    for (size_t i = 1; i < count; i++) {
        const struct reading *x = &list[i];

        r->first = x->when < r->first ? x->when : r->first;
        r->last = x->when > r->last ? x->when : r->last;
        r->lowest = x->room < r->lowest.room ? *x : r->lowest;
        r->highest = x->room > r->highest.room ? *x : r->highest;
    }
}

static bool find_heating(const struct reading *list, size_t count, struct report *r)
{
    int *minutes = malloc(HOURS * sizeof *minutes);
    double total = 0.0;

    if (minutes == NULL) {
        return false;
    }
    for (int hour = 0; hour < HOURS - 1; hour++) {
        minutes[hour] = 0;
    }
    for (size_t i = 0; i < count; i++) {
        /* a reading at 07:00 is about the minutes before it */
        minutes[moment_hour(list[i].when - 60)] += list[i].minutes_on;
        total += list[i].minutes_on;
    }
    r->heating = total / ((double)count * INTERVAL);
    r->busiest_hour = 0;
    for (int hour = 1; hour < HOURS; hour++) {
        if (minutes[hour] > minutes[r->busiest_hour]) {
            r->busiest_hour = hour;
        }
    }
    r->busiest_minutes = minutes[r->busiest_hour];
    free(minutes);
    return true;
}

bool report_make(const struct reading *list, size_t count, struct report *r)
{
    double *degrees = count == 0 ? NULL : malloc(count * sizeof *degrees);

    if (degrees == NULL) {
        return false;
    }
    for (size_t i = 0; i < count; i++) {
        degrees[i] = list[i].room / 10.0;
    }
    r->count = count;
    r->average = average_of(degrees, count);
    r->spread = spread_of(degrees, count, r->average);
    r->median = median_of(degrees, count);
    free(degrees);
    find_extremes(list, count, r);
    return find_heating(list, count, r);
}

static void print_extreme(const char *label, const struct reading *x)
{
    char when[TEXT] = "";

    moment_format(when, sizeof when, "%a %F %H:%M", x->when);
    printf("%-9s%.1f on %s\n", label, x->room / 10.0, when);
}

void report_print(const struct report *r)
{
    char first[TEXT] = "";
    char last[TEXT] = "";

    moment_format(first, sizeof first, "%F %H:%M", r->first);
    moment_format(last, sizeof last, "%F %H:%M", r->last);
    printf("%zu readings from %s to %s\n", r->count, first, last);
    printf("%-9saverage %.1f, median %.1f, spread %.2f\n", "room",
           r->average, r->median, r->spread);
    print_extreme("lowest", &r->lowest);
    print_extreme("highest", &r->highest);
    printf("%-9s%.0f%% of the time", "heating", r->heating * 100.0);
    if (r->busiest_minutes > 0) {
        printf(", most from %02d:00 to %02d:00 (%d min)", r->busiest_hour,
               (r->busiest_hour + 1) % HOURS, r->busiest_minutes);
    }
    printf("\n");
}
