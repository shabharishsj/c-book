#include <stdio.h>

/* 215 becomes "21.5". */
static void text_of(int tenths, char *text, size_t size)
{
    snprintf(text, size, "%d.%d", tenths / 10, tenths % 10);
}

static char last_from_handler[16];

static void handler(void)
{
    text_of(990, last_from_handler, sizeof last_from_handler);
}

static void interrupt(void)
{
    handler();
}

int main(void)
{
    char text[16];

    text_of(215, text, sizeof text);
    interrupt();
    printf("main: %s\n", text);
    printf("handler: %s\n", last_from_handler);
    return 0;
}
