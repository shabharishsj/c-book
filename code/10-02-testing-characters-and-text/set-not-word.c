#include <stdio.h>
#include <string.h>

int main(void)
{
    const char *text = "Every day until the END of May";

    /* up to the word END? */
    printf("[%.*s]\n", (int)strcspn(text, "END"), text);
    return 0;
}
