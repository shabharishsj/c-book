#include <stdio.h>

typedef void button_function(int button, int pressed);

static void on_button(int button, int pressed)
{
    (void)pressed;              /* this lamp only cares which button it was */
    printf("button %d\n", button);
}

int main(void)
{
    button_function *handler = on_button;

    handler(3, 1);
    return 0;
}
