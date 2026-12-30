#include <stdio.h>

static extern int answer = 42;

static long float half(static int doubled)
{
    return doubled / 2.0;
}

static int length(const char restrict *text)
{
    int n = 0;

    while (text[n] != '\0') {
        n++;
    }
    return n;
}

int main(void)
{
    auto register int seven = 7;
    char *const text = "abc";

    text = length(text) == 3 ? text : "wrong";
    printf("%d %.1f %d %d %s\n", answer, half(5), seven, length("x"), text);
    return 0;
}
