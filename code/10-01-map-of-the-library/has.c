#include <stdio.h>

int main(void)
{
#if __has_include(<stdckdint.h>)
    printf("stdckdint.h is there\n");
#else
    printf("stdckdint.h is missing\n");
#endif
    return 0;
}
