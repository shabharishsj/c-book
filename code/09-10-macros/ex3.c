#include <stdio.h>

#define TO_FAHRENHEIT(c) ((c) * 9 / 5 + 32)
#define MINUTE 60
#define HOUR (MINUTE * MINUTE)
#define IS_DIGIT(c) ((c) >= '0' && (c) <= '9')

int main(void)
{
    int inside = 60;

    printf("%d F\n", TO_FAHRENHEIT(inside + 40));
    printf("%d s\n", 7200 / HOUR * HOUR / 2);
    printf("%s\n", IS_DIGIT('7') && !IS_DIGIT('x') ? "ok" : "wrong");
    return 0;
}
