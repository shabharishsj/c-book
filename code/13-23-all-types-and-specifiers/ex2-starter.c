#include <stdint.h>
#include <stdio.h>

/* 1. Seen only in this file. A list of three texts: "off", "slow" and "fast".
      Neither the list nor the texts can be changed. */
const char *names[3];

/* This stands for the hardware. */
static uint32_t registers[4] = {0, 0, 0, 0};

/* 2. A pointer that always points to registers[1]. The hardware can change
      this register at any time, and the program may write to it. */
uint32_t *speed;

/* Returns the text for the speed, and how often it was asked. */
static const char *speed_name(int *questions)
{
    /* 3. A counter that keeps its value from call to call. */
    int asked = 0;
    /* 4. The value of registers[1] at this moment, read through speed.
          After that, this variable does not change any more. */
    uint32_t now = 0;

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
