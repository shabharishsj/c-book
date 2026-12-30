#include <stdio.h>

#define IS_INT_POINTER(p) _Generic((p), int *: 1, default: 0)

#define COUNT(array) \
    (sizeof(array) / sizeof((array)[0]) \
     + 0 * sizeof(char[_Generic(&(array), int (*)[sizeof(array) / sizeof(int)]: 1)]))

int main(void)
{
    int list[7] = {0};
    int *p = list;

    printf("%d %d\n", IS_INT_POINTER(p), IS_INT_POINTER(2.5));
    printf("%zu\n", COUNT(list));
    /* printf("%zu\n", COUNT(p));          does not compile: p is no array */
    return 0;
}
