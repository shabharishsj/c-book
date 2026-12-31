#include <stdio.h>
#include <string.h>

int main(void)
{
    const char divisor[] = "1011";
    char bits[] = "11010011101100" "000";       /* with three zeros behind it */
    const size_t message = strlen(bits) - 3;

    printf("%s\n", bits);
    for (size_t i = 0; i < message; i++) {
        if (bits[i] == '0') {
            continue;
        }
        printf("%*s%s\n", (int)i, "", divisor);
        for (size_t k = 0; k < 4; k++) {
            bits[i + k] = bits[i + k] == divisor[k] ? '0' : '1';        /* XOR */
        }
        printf("%s\n", bits);
    }
    printf("remainder %s\n", bits + message);
    return 0;
}
