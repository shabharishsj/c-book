#include <stdio.h>

double average(int list[])
{
    int count = (int)(sizeof list / sizeof list[0]);

    for (int i = 1; i < count; i++) {
        list[0] += list[i];
    }
    return list[0] / count;
}

int main(void)
{
    int marks[] = {8, 4, 4};

    printf("%.1f\n", average(marks));
    printf("%d %d %d\n", marks[0], marks[1], marks[2]);
    return 0;
}
