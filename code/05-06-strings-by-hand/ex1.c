#include <stdio.h>

int main(void)
{
    char words[3][6] = {"one", "two", "three"};

    words[1][0] = 'T';
    words[2][2] = 'e';
    words[2][3] = 'r';
    printf("%s %s %s\n", words[0], words[1], words[2]);
    printf("%c%c%c\n", words[0][2], words[1][2], words[2][4]);
    return 0;
}
