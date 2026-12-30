#include <assert.h>
#include <stdio.h>

double average(const int list[], int count)
{
    int total = 0;

    assert(count > 0);
    for (int i = 0; i < count; i++) {
        total += list[i];
    }
    return (double)total / count;
}

int main(void)
{
    int marks[] = {8, 4, 4};

    printf("%.1f\n", average(marks, 3));
    printf("%d %d %d\n", marks[0], marks[1], marks[2]);
    return 0;
}
