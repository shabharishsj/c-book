#include <stdio.h>

#if defined __GNUC__            /* GCC and Clang define this */
#define MUST_USE __attribute__((warn_unused_result))
#else
#define MUST_USE                /* other compilers: nothing */
#endif

MUST_USE static int open_valve(int number)
{
    return number < 4 ? 0 : -1;
}

int main(void)
{
    if (open_valve(2) != 0) {
        printf("there is no such valve\n");
        return 1;
    }
    printf("open\n");
    return 0;
}
