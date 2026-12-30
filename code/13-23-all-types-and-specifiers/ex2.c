#include <stdint.h>
#include <stdio.h>

static const char *const names[3] = {"off", "slow", "fast"};

/* This stands for the hardware. */
static uint32_t registers[4] = {0, 0, 0, 0};

static volatile uint32_t *const speed = &registers[1];

/* Returns the text for the speed, and how often it was asked. */
static const char *speed_name(int *questions)
{
    static int asked = 0;
    const uint32_t now = *speed;

    asked++;
    *questions = asked;
    return now < 3 ? names[now] : "unknown";
}

int main(void)
{
    int questions = 0;

    for (uint32_t i = 0; i < 4; i++) {
        registers[1] = i;
        const char *name = speed_name(&questions);

        printf("%d: %s\n", questions, name != NULL ? name : "?");
    }
    return speed == NULL;
}
