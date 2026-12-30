#include <stdio.h>

int main(void)
{
    int day = 0;

    printf("Day (1-7): ");
    if (scanf("%d", &day) != 1) {
        printf("There is no such day.\n");
        return 1;
    }

    switch (day) {
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
        printf("working day\n");
        break;
    case 6:
    case 7:
        printf("weekend\n");
        break;
    default:
        printf("There is no such day.\n");
        return 1;
    }
    return 0;
}
