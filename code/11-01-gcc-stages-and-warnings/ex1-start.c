#include <stdio.h>

int main(void)
{
#if __STDC_VERSION__ >= 202311L
    printf("C23 or newer\n");
#elif __STDC_VERSION__ >= 201112L
    printf("C11 or C17\n");
#else
    printf("older than C11\n");
#endif
    return 0;
}
