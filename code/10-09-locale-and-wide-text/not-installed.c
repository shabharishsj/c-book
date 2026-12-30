#include <locale.h>
#include <stdio.h>

int main(void)
{
    setlocale(LC_ALL, "xx_XX.UTF-8");   /* there is no such country */
    printf("%.1f\n", 21.5);
    printf("%ls\n", L"grün");
    printf("end\n");
    return 0;
}
