#include <stdio.h>

static int count_it(const char *text, char wanted)
{
    /* your code here */
    return 0;
}

int main(void)
{
    printf("%d\n", count_it("reading assembly", 'e'));
    printf("%d\n", count_it("reading assembly", 'x'));
    printf("%d\n", count_it("", 'a'));
    return 0;
}
