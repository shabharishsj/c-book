#include <stdio.h>
#include <string.h>

int main(void)
{
    char text[16] = "abcdef";
    size_t length = strlen(text) + 1;

    memcpy(text + 2, text, length);
    printf("something has been copied\n");
    return 0;
}
