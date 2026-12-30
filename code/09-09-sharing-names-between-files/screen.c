#include <stdio.h>

static int volume = 100;

void screen_show(void);

void screen_show(void)
{
    volume--;
    printf("screen: %d\n", volume);
}
