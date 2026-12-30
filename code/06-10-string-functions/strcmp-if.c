#include <stdio.h>
#include <string.h>

int main(void)
{
    const char *answer = "yes";

    if (strcmp(answer, "yes")) {
        printf("Agreed.\n");
    } else {
        printf("Not agreed.\n");
    }
    return 0;
}
