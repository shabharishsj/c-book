#include <stdio.h>

int main(void)
{
    int level = 2;

    switch (level) {
    case 3:
        printf("all details\n");
        /* fall through */
    case 2:
        printf("warnings\n");
        /* fall through */
    case 1:
        printf("errors\n");
        break;
    default:
        printf("nothing\n");
        break;
    }
    return 0;
}
