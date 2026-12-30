#include <stdio.h>

int main(void)
{
    const int family = 4;
    int people = 4;

    switch (people) {
    case family:
        printf("family ticket\n");
        break;
    default:
        printf("single tickets\n");
        break;
    }
    return 0;
}
