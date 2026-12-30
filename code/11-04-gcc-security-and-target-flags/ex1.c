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

static bool copy_checked(char *target, size_t size, const char *text)
{
    size_t needed = strlen(text) + 1;

    if (needed > size) {
        return false;
    }
    memcpy(target, text, needed);
    return true;
}

int main(void)
{
    const char *names[] = {"Ada", "Barbara", "Margaret"};

    for (int i = 0; i < 3; i++) {
        char memory[ROOM + GUARD];

        memset(memory, '#', sizeof memory);
        if (!copy_checked(memory, ROOM, names[i])) {
            printf("%s: refused\n", names[i]);
            continue;
        }
        printf("%s: %s\n", names[i],
               guard_is_intact(memory) ? "intact" : "damaged");
    }
    return 0;
}
