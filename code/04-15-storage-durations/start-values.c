#include <stdio.h>

int global_number;

int main(void)
{
    static int remembered;
    static double also_remembered;

    printf("%d %d %.1f\n", global_number, remembered, also_remembered);
    return 0;
}
