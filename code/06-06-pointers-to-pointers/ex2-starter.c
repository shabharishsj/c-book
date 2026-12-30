#include <assert.h>
#include <stdio.h>

int read_digits(const char **position)
{
    return 0;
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
