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
        char c = word[i];

        capital = isupper(c) == true;
        digit = isdigit(c) == true;
        sign = ispunct(c) == true;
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
    if (strspn(word, " \t\n") != strlen(word)) {
        printf("contains white space\n");
    }
    return 0;
}
