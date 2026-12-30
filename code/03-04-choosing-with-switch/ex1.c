#include <stdio.h>

int main(void)
{
    int stars = 0;

    printf("Stars: ");
    if (scanf("%d", &stars) != 1) {
        return 1;
    }

    switch (stars) {
    case 5:
    case 4:
        printf("very good\n");
        break;
    case 3:
        printf("good\n");
        break;
    case 2:
    case 1:
        printf("not good\n");
        break;
    default:
        printf("no stars\n");
        break;
    }
    printf("stars: %d\n", stars);
    return 0;
}
