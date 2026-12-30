#include <stdio.h>

int main(void)
{
    int days = 0;
    int first = 0;

    printf("Days and first weekday: ");
    if (scanf("%d %d", &days, &first) != 2 || days < 28 || days > 31 || first < 1 || first > 7) {
        printf("Wrong input.\n");
        return 1;
    }

    printf(" Mo Tu We Th Fr Sa Su\n");
    for (int i = 1; i < first; i++) {
        printf("   ");
    }
    for (int day = 1; day <= days; day++) {
        printf("%3d", day);
        if ((day + first - 1) % 7 == 0) {
            printf("\n");
        }
    }
    if ((days + first - 1) % 7 != 0) {
        printf("\n");
    }
    return 0;
}
