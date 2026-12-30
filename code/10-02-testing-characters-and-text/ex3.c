#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

int main(int argc, char *argv[])
{
    bool capital = false;
    bool digit = false;
    bool sign = false;

    if (argc != 2) {
        fprintf(stderr, "Usage: check PASSWORD\n");
        return 2;
    }

    const char *word = argv[1];

    for (int i = 0; word[i] != '\0'; i++) {
        unsigned char c = (unsigned char)word[i];

        capital = capital || isupper(c);
        digit = digit || isdigit(c);
        sign = sign || ispunct(c);
    }
    if (strlen(word) < 8) {
        printf("too short\n");
    }
    if (!capital) {
        printf("no capital letter\n");
    }
    if (!digit) {
        printf("no digit\n");
    }
    if (!sign) {
        printf("no sign\n");
    }
    if (word[strcspn(word, " \t\n")] != '\0') {
        printf("contains white space\n");
    }
    return 0;
}
