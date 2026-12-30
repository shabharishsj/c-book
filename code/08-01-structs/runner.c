#include <stdio.h>

struct runner {
    const char *name;
    int number;
    double seconds;
};

int main(void)
{
    struct runner ada = {"Ada", 7, 14.2};

    ada.seconds = 13.8;
    printf("%d %s %.1f\n", ada.number, ada.name, ada.seconds);
    return 0;
}
