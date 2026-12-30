#include <stdio.h>
#include <string.h>

int main(void)
{
    const char *text = "aabbc-12";

    printf("%zu\n", strspn(text, "abc"));
    printf("%zu\n", strcspn(text, "-"));
    printf("%zu\n", strspn(text, "b"));
    printf("%zu\n", strcspn(text, "xyz"));
    return 0;
}
