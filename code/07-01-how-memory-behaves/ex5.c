#include <stdint.h>
#include <stdio.h>
#include <string.h>

enum { LAST = 10 };

uintptr_t measure(int depth, uintptr_t first)
{
    char room[100];
    uintptr_t here = (uintptr_t)room;
    uintptr_t result = 0;

    memset(room, depth, sizeof room);
    if (depth == 0) {
        result = measure(1, here);
    } else if (depth < LAST) {
        result = measure(depth + 1, first);
    } else {
        result = (first - here) / LAST;    /* the stack grows downwards */
    }
    /* use the array after the call, so that it must exist until then */
    return room[depth] == depth ? result : 0;
}

int main(void)
{
    uintptr_t bytes = measure(0, 0);

    printf("%s\n", bytes >= 100 && bytes <= 1000 ? "plausible" : "strange");
    return 0;
}
