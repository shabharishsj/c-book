#include <stdio.h>

void print_list(const int list[], size_t count)
{
    for (size_t i = 0; i < count; i++) {
        printf("%d ", list[i]);
    }
    printf("\n");
}

int main(void)
{
    int a[] = {2, 3, 5, 7, 11, 13, 17, 19};
    size_t count = sizeof a / sizeof a[0];

    print_list(a, count / 2);
    print_list(a + count / 2, count - count / 2);
    print_list(a + count - 1, 1);
    return 0;
}
