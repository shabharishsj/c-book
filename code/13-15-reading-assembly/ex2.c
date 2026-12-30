#include <stdio.h>

static int count_it(const char *text, char wanted)
{
    int count = 0;

    while (*text != '\0') {
        if (*text == wanted) {
            count++;
        }
        text++;
    }
    return count;
}

int main(void)
{
    printf("%d\n", count_it("reading assembly", 'e'));
    printf("%d\n", count_it("reading assembly", 'x'));
    printf("%d\n", count_it("", 'a'));
    return 0;
}
