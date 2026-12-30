#include <stdbool.h>
#include <stdio.h>

int main(void)
{
    int code = 1234;

    bool door_opens = (code = 9999);

    printf("door opens: %d\n", door_opens);
    printf("code: %d\n", code);
    return 0;
}
