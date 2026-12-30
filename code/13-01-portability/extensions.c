#include <stdio.h>

int main(void)
{
    int hour = 14;
    int name_length = 0;

    switch (hour) {
    case 6 ... 11:                      /* a range */
        printf("morning\n");
        break;
    case 12 ... 17:
        printf("afternoon\n");
        break;
    default:
        printf("evening or night\n");
        break;
    }
    printf("%d\n", name_length ?: 20);  /* the same as name_length ? name_length : 20 */
    return 0;
}
