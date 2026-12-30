#include <stdio.h>

struct folder {
    const char *name;
    struct folder parent;
};

int main(void)
{
    printf("%zu\n", sizeof(struct folder));
    return 0;
}
