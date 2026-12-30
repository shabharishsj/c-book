#include <stdio.h>

int main(void)
{
#ifdef NDEBUG
    printf("asserts are off\n");
#else
    printf("asserts are on\n");
#endif
    return 0;
}
