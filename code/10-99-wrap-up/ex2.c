#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

struct run {
    char name[10];
    time_t day;
    double pace;                        /* seconds per kilometre */
};

/* The fastest first. */
static int compare(const void *a, const void *b)
{
    const struct run *x = a;
    const struct run *y = b;

    return (x->pace > y->pace) - (x->pace < y->pace);
}

/* A number that is more than 0, and nothing else. */
static bool parse_positive(const char *text, double *result)
{
    char *end = NULL;
    double x = strtod(text, &end);

    if (end == text || *end != '\0' || !(x > 0.0 && x < 1e6)) {
        return false;
    }
    *result = x;
    return true;
}

/* Reads "Ada;1800000000;10.0;3015". */
static bool parse(const char *line, struct run *r)
{
    char km_text[12] = "";
    char seconds_text[12] = "";
    long long day = 0;
    double km = 0.0;
    double seconds = 0.0;

    if (sscanf(line, "%9[^;];%lld;%11[^;];%11s", r->name, &day,
               km_text, seconds_text) != 4
        || !parse_positive(km_text, &km)
        || !parse_positive(seconds_text, &seconds)) {
        return false;
    }
    r->day = (time_t)day;
    r->pace = seconds / km;
    return true;
}

static void print_date(const char *label, time_t day)
{
    const struct tm *date = gmtime(&day);
    char text[20] = "";

    if (date != NULL && strftime(text, sizeof text, "%F", date) > 0) {
        printf("%s %s", label, text);
    }
}

int main(void)
{
    const char *const lines[] = {
        "Ada;1800000000;10.0;3018", "Bob;1800086400;5.0;1560",
        "Mia;1800172800;8.0;2399.6", "100%Max;1800259200;10.0;3014",
        "Tom;1800259200;five;1500"
    };
    struct run runs[5] = {0};
    size_t count = 0;

    for (size_t i = 0; i < 5; i++) {
        count += parse(lines[i], &runs[count]);
    }
    if (count < 5) {
        printf("%zu line skipped\n", 5 - count);
    }

    time_t first = runs[0].day;
    time_t last = runs[count - 1].day;

    qsort(runs, count, sizeof runs[0], compare);
    for (size_t i = 0; i < count; i++) {
        long seconds = lround(runs[i].pace);

        printf("%-8s %ld:%02ld", runs[i].name, seconds / 60, seconds % 60);
        print_date(" on", runs[i].day);
        printf("\n");
    }
    print_date("from", first);
    print_date(" to", last);
    printf("\n");
    return 0;
}
