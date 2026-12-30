#include <stdio.h>

int main(void)
{
    int number = 200;
    const char *bytes = (const char *)&number;

    for (size_t i = 0; i < sizeof number; i++) {
        printf("%02x ", bytes[i]);
    }
    printf("\n");
    return 0;
}
