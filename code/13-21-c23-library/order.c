#include <stdbit.h>
#include <stdio.h>

int main(void)
{
#if __STDC_ENDIAN_NATIVE__ == __STDC_ENDIAN_LITTLE__
    printf("the lowest byte comes first\n");
#elif __STDC_ENDIAN_NATIVE__ == __STDC_ENDIAN_BIG__
    printf("the highest byte comes first\n");
#else
    printf("something else\n");
#endif
    return 0;
}
