#include <ctype.h>
#include <stdio.h>
#include <string.h>

int main(void)
{
    char word[32] = "";
    int digits = 0;

    if (scanf("%32s", word) != 1) {
        return 1;
    }
    for (size_t i = 0; i < sizeof word; i++) {
        if (isdigit((unsigned char)word[i]) == 1) {
            digits++;
        }
    }
    if (strlen(word) >= 8 && digits >= 1 && strstr(word, "password")) {
        printf("good\n");
    } else {
        printf("bad\n");
    }
    return 0;
}
