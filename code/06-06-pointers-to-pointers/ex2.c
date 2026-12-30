#include <assert.h>
#include <stdio.h>

int read_digits(const char **position)
{
    const char *p = *position;
    int number = 0;

    while (*p >= '0' && *p <= '9') {
        number = number * 10 + (*p - '0');
        p++;
    }
    *position = p;
    return number;
}

int main(void)
{
    const char *text = "12+345";
    int a = read_digits(&text);

    assert(a == 12);
    assert(*text == '+');
    text++;

    int b = read_digits(&text);

    assert(*text == '\0');
    printf("%d + %d = %d\n", a, b, a + b);
    return 0;
}
