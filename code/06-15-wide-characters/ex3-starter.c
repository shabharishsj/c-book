#include <stdio.h>
#include <string.h>
#include <wchar.h>

int main(void)
{
    const wchar_t *name = L"José";

    printf("Hello, %s!\n", name);
    printf("%zu letters\n", strlen((const char *)name));
    return 0;
}
