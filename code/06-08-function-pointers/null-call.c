#include <stdio.h>

typedef void (*Handler)(void);

int main(void)
{
    Handler on_alarm = NULL;

    printf("An alarm!\n");
    on_alarm();
    return 0;
}
