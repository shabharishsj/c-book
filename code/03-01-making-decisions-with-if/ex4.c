#include <stdio.h>

int main(void)
{
    int points = 73;
    char mark = 'F';

    if (points >= 90) {
        mark = 'A';
    } else if (points >= 75) {
        mark = 'B';
    } else if (points >= 60) {
        mark = 'C';
    } else if (points >= 50) {
        mark = 'D';
    }

    printf("Mark: %c\n", mark);
    printf("Missing: %d\n", 100 - points);
    return 0;
}
