#include <stdio.h>

struct task {
    const char *name;
    int period;
    int work;
};

int main(void)
{
    const struct task tasks[] = {{"audio", 5, 2}, {"radio", 20, 5}, {"log", 100, 10}};
    int percent = 0;

    for (int i = 0; i < 3; i++) {
        percent += 100 * tasks[i].work / tasks[i].period;
        printf("with %s: %d%%\n", tasks[i].name, percent);
    }
    return 0;
}
