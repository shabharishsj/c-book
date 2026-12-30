#include <stdio.h>

#define BUTTON_HANDLER(name)                  \
    static void on_ ## name(void)             \
    {                                         \
        printf("button %s pressed\n", #name); \
    }

BUTTON_HANDLER(start)
BUTTON_HANDLER(stop)

int main(void)
{
    on_start();
    on_stop();
    return 0;
}
