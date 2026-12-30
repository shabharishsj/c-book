#include <stdio.h>

int calls = 0;

void count_call(void)
{
    calls++;
}

int main(void)
{
    count_call();
    count_call();
    count_call();
    printf("%d calls\n", calls);
    return 0;
}
