#include <stdio.h>

int main(void)
{
    char quote = '\'';

    printf("name\tage\n");
    printf("Ada\t36\n");
    printf("Charles\t79\n");
    printf("%cquoted%c\n", quote, quote);
    return 0;
}
