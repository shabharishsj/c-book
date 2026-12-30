#include <stdio.h>

int main(void)
{
    char password[] = "secret";

    if (password == "secret") {
        printf("Welcome\n");
    } else {
        printf("Wrong password\n");
    }
    return 0;
}
