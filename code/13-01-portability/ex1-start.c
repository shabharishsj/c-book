#include <stdio.h>

int main(void)
{
    char level = 100;

    level += 50;
    if (level > 120) {
        printf("alarm\n");
    } else {
        printf("fine\n");
    }
    return 0;
}
