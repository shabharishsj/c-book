#include <stdio.h>
#include <stdlib.h>
#include <string.h>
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

    return (int)(x->pace - y->pace);
}

/* Reads "Ada;1800000000;10.0;3015". */
static int parse(const char *line, struct run *r)
{
    char km_text[12] = "";
    char seconds_text[12] = "";
    long long day = 0;

    if (sscanf(line, "%9[^;];%lld;%11[^;];%11s", r->name, &day,
               km_text, seconds_text) != 4) {
        return 0;
    }

    double km = atof(km_text);
    double seconds = atof(seconds_text);

    r->day = (time_t)day;
    r->pace = seconds / km;
    return 1;
}

static void print_date(const char *label, const struct tm *date)
{
    printf("%s %d-%02d-%02d", label, date->tm_year + 1900,
           date->tm_mon, date->tm_mday);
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
        count += (size_t)parse(lines[i], &runs[count]);
    }
    if (count < 5) {
        printf("%zu line skipped\n", 5 - count);
    }

    time_t first = runs[0].day;
    time_t last = runs[count - 1].day;
    const struct tm *from = gmtime(&first);
    const struct tm *to = gmtime(&last);

    qsort(runs, count, sizeof runs[0], compare);
    for (size_t i = 0; i < count; i++) {
        int seconds = (int)runs[i].pace;

        printf(runs[i].name);
        printf("%*s %d:%02d", 8 - (int)strlen(runs[i].name), "",
               seconds / 60, seconds % 60);
        print_date(" on", gmtime(&runs[i].day));
        printf("\n");
    }
    print_date("from", from);
    print_date(" to", to);
    printf("\n");
    return 0;
}
