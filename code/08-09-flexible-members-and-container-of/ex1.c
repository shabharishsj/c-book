#include <stddef.h>
#include <stdio.h>

struct pair {
    int first;
    int second;
};

struct row {
    int count;
    int capacity;
    int items[];
};

int main(void)
{
    struct pair p = {10, 20};
    int *s = &p.second;
    struct pair *back = (struct pair *)((char *)s - offsetof(struct pair, second));

    printf("%zu\n", sizeof(struct row));
    printf("%d %d\n", back->first, *s);
    back->first = 7;
    printf("%d\n", p.first);
    return 0;
}
