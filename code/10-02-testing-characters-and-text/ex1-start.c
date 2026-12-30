#include <stdio.h>
#include <string.h>

int main(void)
{
    const char *text = "aabbc-12";

    printf("%zu\n", strspn(text, "ab"));
    printf("%zu\n", strcspn(text, "0123456789"));
    printf("%zu\n", strspn(text, "b"));
    printf("%zu\n", strcspn(text, "xyz"));
    return 0;
}
