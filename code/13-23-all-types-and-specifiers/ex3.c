#include <stdio.h>

static int answer = 42;

static double half(int doubled)
{
    return doubled / 2.0;
}

static int length(const char *restrict text)
{
    int n = 0;

    while (text[n] != '\0') {
        n++;
    }
    return n;
}

int main(void)
{
    int seven = 7;
    const char *text = "abc";

    text = length(text) == 3 ? text : "wrong";
    printf("%d %.1f %d %d %s\n", answer, half(5), seven, length("x"), text);
    return 0;
}
