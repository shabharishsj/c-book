#include <stdio.h>
#include <wchar.h>

int main(void)
{
    int result = printf("%ls\n", L"Zoë");

    printf("result: %d\n", result);
    return 0;
}
