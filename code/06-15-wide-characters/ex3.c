#include <locale.h>
#include <stdio.h>
#include <wchar.h>

int main(void)
{
    const wchar_t *name = L"José";

    setlocale(LC_ALL, "");
    printf("Hello, %ls!\n", name);
    printf("%zu letters\n", wcslen(name));
    return 0;
}
