#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#define ROOM 8
#define GUARD 4

static bool guard_is_intact(const char *memory)
{
    for (int i = ROOM; i < ROOM + GUARD; i++) {
        if (memory[i] != '#') {
            return false;
        }
    }
    return true;
}

int main(void)
{
    const char *names[] = {"Ada", "Barbara", "Margaret"};

    for (int i = 0; i < 3; i++) {
        char memory[ROOM + GUARD];

        memset(memory, '#', sizeof memory);
        memcpy(memory, names[i], strlen(names[i]) + 1);
        printf("%s: %s\n", names[i],
               guard_is_intact(memory) ? "intact" : "damaged");
    }
    return 0;
}
