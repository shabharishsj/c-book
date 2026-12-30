#include <ctype.h>
#include <stdio.h>
#include <string.h>

int main(void)
{
    char word[32] = "";
    int digits = 0;

    if (scanf("%31s", word) != 1) {
        return 1;
    }
    for (size_t i = 0; word[i] != '\0'; i++) {
        if (isdigit((unsigned char)word[i])) {
            digits++;
        }
    }
    if (strlen(word) >= 8 && digits >= 1 && strstr(word, "password") == NULL) {
        printf("good\n");
    } else {
        printf("bad\n");
    }
    return 0;
}
