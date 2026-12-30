#include <stdio.h>

typedef void (*Handler)(int);

static Handler on_alarm = NULL;

void set_handler(Handler handler)
{
    handler = on_alarm;
}

void check(int value)
{
    printf("%d: ", value);
    if (value > 90 && on_alarm == NULL) {
        on_alarm(value);
    } else {
        printf("ok\n");
    }
}

void shout(int value)
{
    printf("ALARM at %d\n", value);
}

int main(void)
{
    set_handler(shout(0));
    check(75);
    check(95);
    check(80);
    return 0;
}
