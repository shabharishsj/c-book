#include <stdio.h>
#include <math.h>

static int isupper(int c)
{
    return c >= 'A' && c <= 'Z';
}

int main(void)
{
    const char *word = "Header";
    double inside = 20.5;
    double outside = 23.0;

    printf("%zu letters\n", strlen(word));
    printf("%.1f degrees\n", (double)abs(inside - outside));
    printf("capital letter: %s\n", isupper((unsigned char)word[0]) != 0 ? "yes" : "no");
    return EXIT_SUCCESS;
}
