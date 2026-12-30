#include <stdio.h>
#include <unistd.h>

static volatile int ready = 0;

static void wait_for_answer(void)
{
    while (!ready) {
        usleep(1000);
    }
}

int main(void)
{
    wait_for_answer();
    printf("done\n");
    return 0;
}
