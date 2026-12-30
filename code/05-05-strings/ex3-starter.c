#include <stdio.h>

int main(void)
{
    char first[3] = {'A', 'd', 'a'};
    char last[] = "Lovelace";

    printf("%s. ", first[0]);
    printf("%c.\n", last[1]);
    printf("%s %s\n", first, last);
    return 0;
}
