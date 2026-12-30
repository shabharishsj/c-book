#include <stdio.h>

int main(void)
{
    const char text[] = "21 \xC2\xB0" "C";      /* 21 °C, in UTF-8 */
    int special = 0;

    for (int i = 0; text[i] != '\0'; i++) {
        int code = text[i];

        if (code < 0) {                 /* ASCII is 0 to 127 */
            special++;
        }
    }
    printf("%d special bytes\n", special);
    return 0;
}
