#include <stdbool.h>
#include <stdio.h>

enum { LARGEST = 1000000 };

int main(void)
{
    static bool seen[LARGEST + 1];
    int received = 0;
    int twice = 0;
    int late = 0;
    int newest = 0;
    int number = 0;

    while (scanf("%d", &number) == 1 && number >= 1 && number <= LARGEST) {
        received++;
        if (seen[number]) {
            twice++;
            continue;
        }
        seen[number] = true;
        if (number < newest) {
            late++;
        } else {
            newest = number;
        }
    }
    printf("received %d\n", received);
    printf("lost %d\n", newest - (received - twice));
    printf("double %d\n", twice);
    printf("late %d\n", late);
    return 0;
}
