#include <stdio.h>
#include <threads.h>

static int greet(void *argument)
{
    printf("I am number %d\n", *(int *)argument);
    return 0;
}

int main(void)
{
    thrd_t threads[4];

    for (int i = 0; i < 4; i++) {
        thrd_create(&threads[i], greet, &i);    /* all get the same address */
    }
    for (int i = 0; i < 4; i++) {
        thrd_join(threads[i], NULL);
    }
    return 0;
}
