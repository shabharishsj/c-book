#include <stdio.h>
#include <wchar.h>

int main(void)
{
    char narrow[8] = "";
    wchar_t wide[8] = L"";
    int a = snprintf(narrow, 8, "%d degrees", 21);
    int b = swprintf(wide, 8, L"%d degrees", 21);

    printf("%d %d\n", a, b);
    return 0;
}
