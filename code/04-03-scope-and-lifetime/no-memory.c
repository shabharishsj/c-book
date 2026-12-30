#include <stdio.h>

void count_call(void)
{
    int calls = 0;

    calls++;
    printf("call number %d\n", calls);
}

int main(void)
{
    count_call();
    count_call();
    count_call();
    return 0;
}
