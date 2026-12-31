#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#define READINGS 20000
#define WINDOW     100
#define LINES     2000

static int readings[READINGS];          /* tenths of a degree */
static int smooth[READINGS];
static char report[LINES * 16];

static void make_readings(void)
{
    unsigned int x = 1;

    for (int i = 0; i < READINGS; i++) {
        x = x * 1103515245u + 12345u;
        readings[i] = 200 + (int)(x >> 16) % 50;
    }
}

/* How much do the values spread? With a square root at the end. */
static double spread(void)
{
    double sum = 0.0;
    double squares = 0.0;

    for (int i = 0; i < READINGS; i++) {
        double value = readings[i] / 10.0;

        sum += value;
        squares += value * value;
    }

    double average = sum / READINGS;

    return sqrt(squares / READINGS - average * average);
}

/* Each value becomes the average of the last WINDOW values. */
static void make_smooth(void)
{
    for (int i = 0; i < READINGS; i++) {
        int from = i >= WINDOW ? i - WINDOW + 1 : 0;
        int sum = 0;

        for (int k = from; k <= i; k++) {
            sum += readings[k];
        }
        smooth[i] = sum / (i - from + 1);
    }
}

static size_t used;                     /* so many characters are in the report */

/* Adds a text at the end of the report. */
static void append(const char *text)
{
    while (*text != '\0') {
        report[used] = *text;
        used++;
        text++;
    }
    report[used] = '\0';
}

static void make_report(void)
{
    char line[32];

    for (int i = 0; i < LINES; i++) {
        snprintf(line, sizeof line, "%d;%d\n", i, smooth[i * (READINGS / LINES)]);
        append(line);
    }
}

int main(void)
{
    size_t length = 0;

    make_readings();
    double s = spread();

    make_smooth();
    make_report();
    while (report[length] != '\0') {
        length++;
    }
    printf("spread %.2f, report of %zu characters\n", s, length);
    return 0;
}
