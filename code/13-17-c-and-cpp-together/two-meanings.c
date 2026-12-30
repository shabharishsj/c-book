#include <stdio.h>

int box[10];

int main(void)
{
    struct box {
        char content;
    };

    printf("%zu %zu\n", sizeof 'A', sizeof(box));
    return 0;
}
