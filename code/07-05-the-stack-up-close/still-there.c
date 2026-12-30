#include <stdio.h>

int *leave_something(void)
{
    int secret = 1234;
    int *place = &secret;

    return place;
}

int main(void)
{
    int *place = leave_something();

    printf("back in main\n");
    return place == NULL;
}
