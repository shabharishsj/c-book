#include <ctype.h>
#include <stdio.h>

int main(void)
{
    const char *text = "Room 42, 3rd floor!";
    int digits = 0;
    int letters = 0;

    for (const char *p = text; *p != '\0'; p++) {
        unsigned char c = (unsigned char)*p;

        if (isdigit(c)) {
            digits++;
        } else if (isalpha(c)) {
            letters++;
        }
        printf("%c", toupper(c));
    }
    printf("\n%d digits, %d letters\n", digits, letters);
    return 0;
}
