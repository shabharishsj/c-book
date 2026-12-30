#include <stdio.h>

static int is_heap(const int *items, int count)
{
    /* your code here */
    (void)items;
    (void)count;
    return 0;
}

int main(void)
{
    const int a[] = {1, 5, 2, 9, 5, 3};
    const int b[] = {1, 2, 3, 4, 5, 6};
    const int c[] = {1, 5, 2, 4, 6, 3};
    const int d[] = {7};

    printf("%d %d %d %d %d\n", is_heap(a, 6), is_heap(b, 6), is_heap(c, 6),
           is_heap(d, 1), is_heap(d, 0));
    return 0;
}
