#include <stdio.h>

int main(void)
{
    const char *word = "\xC3\xA9t\xC3\xA9";         /* "été" in UTF-8 */

    for (int i = 0; word[i] != '\0'; i++) {
        printf("%4d %4d\n", word[i], (unsigned char)word[i]);
    }
    return 0;
}
