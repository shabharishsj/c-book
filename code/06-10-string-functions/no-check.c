#include <stdio.h>
#include <string.h>

int main(void)
{
    const char *mail = "ada at example.org";
    const char *at = strchr(mail, '@');

    printf("looking...\n");
    printf("%c\n", *(at + 1));
    return 0;
}
