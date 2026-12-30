#include <stdio.h>

int main(void)
{
    int hour = 23;
    int total = 0;
    int count = 0;
    char letter = 'e';

    if (hour < 0 || hour > 23) {
        printf("hour is wrong\n");
    } else {
        printf("hour is valid\n");
    }

    if (count != 0 && total / count > 0) {
        printf("average above 0\n");
    } else {
        printf("no data\n");
    }

    if (letter == 'a' || letter == 'e' || letter == 'i' || letter == 'o' || letter == 'u') {
        printf("it is a vowel\n");
    }
    return 0;
}
