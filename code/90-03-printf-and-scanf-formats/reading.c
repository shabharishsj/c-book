#include <stdio.h>

int main(void)
{
    int day = 0;
    int month = 0;
    double price = 0.0;
    char word[6] = "";
    char rest[20] = "";
    char c = '?';
    int used = 0;

    printf("%d", sscanf("24.12.", "%d.%d.", &day, &month));
    printf(" -> %d %d\n", day, month);
    printf("%d", sscanf("cost: 9.95 euros", "cost: %lf", &price));
    printf(" -> %.2f\n", price);
    printf("%d", sscanf("wonderful day", "%5s%19[^\n]", word, rest));
    printf(" -> [%s] [%s]\n", word, rest);
    printf("%d", sscanf("  x", " %c%n", &c, &used));
    printf(" -> %c, %d characters\n", c, used);
    printf("%d\n", sscanf("abc", "%d", &day));
    printf("%d\n", sscanf("", "%d", &day));
    return 0;
}
