#include <stdio.h>

void visitor_enters(void)
{
    static int visitors = 0;

    visitors++;
    printf("Visitor number %d\n", visitors);
}

int main(void)
{
    visitor_enters();
    visitor_enters();
    visitor_enters();
    return 0;
}
