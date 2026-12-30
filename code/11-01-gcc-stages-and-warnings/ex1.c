#include <stdio.h>

int main(void)
{
#if __STDC_VERSION__ >= 202311L
    printf("C23 or newer\n");
#elif __STDC_VERSION__ >= 201710L
    printf("C17\n");
#elif __STDC_VERSION__ >= 201112L
    printf("C11\n");
#else
    printf("older than C11\n");
#endif
#ifdef __STRICT_ANSI__
    printf("strict\n");
#else
    printf("with GNU extensions\n");
#endif
    return 0;
}
