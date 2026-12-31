#include <stdio.h>

struct output {
    void (*put)(void *context, char c);
    void *context;
};

static void put_plain(void *context, char c)
{
    (void)context;
    putchar(c);
}

static void put_counted(void *context, char c)
{
    int *count = context;

    (*count)++;
    putchar(*count % 2 == 0 ? '.' : c);
}

static void write_text(const struct output *o, const char *text)
{
    for (; *text != '\0'; text++) {
        o->put(o->context, *text);
    }
}

int main(void)
{
    int a = 0;
    int b = 1;
    struct output outputs[] = {{put_plain, NULL}, {put_counted, &a}, {put_counted, &b}};

    for (int i = 0; i < 3; i++) {
        write_text(&outputs[i], "abc");
        putchar(' ');
    }
    printf("%d %d\n", a, b);
    return 0;
}
