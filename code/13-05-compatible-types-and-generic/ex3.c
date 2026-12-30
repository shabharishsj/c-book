#include <stdbool.h>
#include <stdio.h>

static void log_int(long long x) { printf("int %lld\n", x); }
static void log_real(double x) { printf("real %.1f\n", x); }
static void log_letter(char x) { printf("letter %c\n", x); }
static void log_flag(bool x) { printf("flag %s\n", x ? "yes" : "no"); }

#define LOG(x) _Generic((x), \
    float: log_real,         \
    double: log_real,        \
    char: log_letter,        \
    bool: log_flag,          \
    int: log_int,            \
    long: log_int,           \
    long long: log_int)(x)

int main(void)
{
    char grade = 'b';
    bool ready = true;
    float level = 0.5f;
    long distance = 5000000000;

    LOG(7);
    LOG(grade);
    LOG(ready);
    LOG(level);
    LOG(distance);
    return 0;
}
