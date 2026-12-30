#include <stdio.h>

int main(void)
{
#ifdef __STDC_IEC_559__
    printf("floating point as in Annex F\n");
#else
    printf("no promise beyond the basic rules\n");
#endif
    return 0;
}
