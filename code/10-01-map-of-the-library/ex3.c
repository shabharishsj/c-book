#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void)
{
    const char *word = "Header";
    double inside = 20.5;
    double outside = 23.0;

    printf("%zu letters\n", strlen(word));
    printf("%.1f degrees\n", fabs(inside - outside));
    printf("capital letter: %s\n", isupper((unsigned char)word[0]) != 0 ? "yes" : "no");
    return EXIT_SUCCESS;
}
