#include <stdio.h>

/* 215 becomes "21.5". */
static const char *text_of(int tenths)
{
    static char text[16];

    snprintf(text, sizeof text, "%d.%d", tenths / 10, tenths % 10);
    return text;
}

static char last_from_handler[16];

static void handler(void)
{
    snprintf(last_from_handler, sizeof last_from_handler, "%s", text_of(990));
}

static void interrupt(void)
{
    handler();
}

int main(void)
{
    const char *text = text_of(215);

    interrupt();
    printf("main: %s\n", text);
    printf("handler: %s\n", last_from_handler);
    return 0;
}
