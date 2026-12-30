#include <stdio.h>

int main(void)
{
    char first[] = "Ada";
    char last[] = "Lovelace";

    printf("%c. ", first[0]);
    printf("%c.\n", last[0]);
    printf("%s %s\n", first, last);
    return 0;
}
