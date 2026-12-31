#include <stdio.h>

enum { TASKS = 30, HANDLERS = 100, PRIORITIES = 256, FRAME = 32, MOST = 100000 };

int main(void)
{
    int largest[PRIORITIES];
    char line[100];
    int number = 0;
    int tasks = 0;
    int handlers = 0;
    int levels = 0;
    long own = 0;                               /* of all tasks together */
    long nested = 0;                            /* one handler of each priority */

    for (int i = 0; i < PRIORITIES; i++) {
        largest[i] = -1;
    }
    while (fgets(line, sizeof line, stdin) != NULL) {
        char name[16] = "";
        char rest[2] = "";
        int priority = 0;
        int bytes = 0;

        number++;
        if (sscanf(line, "task %15s %d %1s", name, &bytes, rest) == 2 && bytes >= 0
            && bytes <= MOST && tasks < TASKS) {
            own += bytes;
            tasks++;
        } else if (sscanf(line, "handler %15s %d %d %1s", name, &priority, &bytes, rest) == 3
                   && priority >= 0 && priority < PRIORITIES && bytes >= 0 && bytes <= MOST
                   && handlers < HANDLERS) {
            largest[priority] = bytes > largest[priority] ? bytes : largest[priority];
            handlers++;
        } else {
            fprintf(stderr, "line %d: wrong\n", number);
            return 2;
        }
    }
    for (int i = 0; i < PRIORITIES; i++) {
        if (largest[i] >= 0) {
            nested += largest[i];
            levels++;
        }
    }

    long one = own + tasks * (nested + (long)levels * FRAME);
    long two = own + nested + (levels > 0 ? (long)tasks * FRAME + (long)(levels - 1) * FRAME : 0);

    printf("one pointer: %ld bytes\n", one);
    printf("two pointers: %ld bytes\n", two);
    printf("saved: %ld bytes\n", one - two);
    return 0;
}
