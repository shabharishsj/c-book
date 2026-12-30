#include <stdio.h>
#include <string.h>

int main(void)
{
    char menu[40] = "Café 3 €";

    printf("%zu\n", strlen(menu));
    printf("%s\n", strchr(menu, '3'));
    printf("%td\n", strstr(menu, "€") - menu);
    printf("%d\n", (unsigned char)menu[3] > 127);
    return 0;
}
