#include <stdio.h>

typedef int (*Change)(int);

void change_all(int list[], size_t count, Change change)
{
    /* your code */
}

void print_list(const int list[], size_t count)
{
    for (size_t i = 0; i < count; i++) {
        printf("%d ", list[i]);
    }
    printf("\n");
}

int main(void)
{
    int list[] = {1, 2, 3, 4};

    change_all(list, 4, square);
    print_list(list, 4);
    change_all(list, 4, negate);
    print_list(list, 4);
    return 0;
}
