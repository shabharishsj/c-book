#include <assert.h>
#include <stdbool.h>
#include <stdio.h>

enum { MONDAY, TUESDAY, WEDNESDAY, THURSDAY, FRIDAY, SATURDAY, SUNDAY, DAYS };

typedef struct {
    double value;
} Celsius;

typedef struct {
    double value;
} Fahrenheit;

typedef struct {
    bool measured;
    Celsius temperature;
} Day;

static Fahrenheit to_fahrenheit(Celsius c)
{
    return (Fahrenheit){c.value * 9.0 / 5.0 + 32.0};
}

static Celsius to_celsius(Fahrenheit f)
{
    return (Celsius){(f.value - 32.0) * 5.0 / 9.0};
}

static Celsius celsius_average(const Celsius *values, size_t count)
{
    double sum = 0.0;

    if (count == 0) {
        return (Celsius){0.0};
    }
    for (size_t i = 0; i < count; i++) {
        sum += values[i].value;
    }
    return (Celsius){sum / (double)count};
}

int main(void)
{
    static const Day week[DAYS] = {
        [MONDAY] = {.measured = true, .temperature = {18.0}},
        [WEDNESDAY] = {.measured = true, .temperature = {21.5}},
        [FRIDAY] = {.measured = true, .temperature = {24.5}}
    };
    Celsius values[DAYS];
    size_t count = 0;

    assert(to_celsius((Fahrenheit){212.0}).value == 100.0);

    for (int day = 0; day < DAYS; day++) {
        if (week[day].measured) {
            values[count] = week[day].temperature;
            count++;
        }
    }

    Celsius average = celsius_average(values, count);

    printf("%zu days, average %.1f C = %.1f F\n",
           count, average.value, to_fahrenheit(average).value);
    return 0;
}
