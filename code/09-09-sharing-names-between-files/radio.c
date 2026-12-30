#include <stdio.h>

int volume = 3;

void knob_turn(void);
void screen_show(void);

int main(void)
{
    knob_turn();
    screen_show();
    printf("main: %d\n", volume);
    return 0;
}
