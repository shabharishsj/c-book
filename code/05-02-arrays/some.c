#include <stdio.h>

enum { MAX = 100 };

int main(void)
{
    int marks[MAX] = {0};
    int used = 0;
    int mark = 0;

    printf("Marks (-1 to end): ");
    while (used < MAX && scanf("%d", &mark) == 1 && mark >= 0) {
        marks[used] = mark;
        used++;
    }

    printf("%d marks, the last one is %d\n", used, used > 0 ? marks[used - 1] : 0);
    return 0;
}
