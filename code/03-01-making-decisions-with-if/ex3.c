#include <stdio.h>

int main(void)
{
    int code = 1234;

    if (code == 4711) {
        printf("Welcome!\n");
        printf("The door opens.\n");
    } else {
        printf("Wrong code.\n");
    }
    printf("Goodbye.\n");
    return 0;
}
