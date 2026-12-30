#include <stdio.h>
#include <wchar.h>

int main(void)
{
    wchar_t name[8] = L"";

    printf("room for %zu characters?\n", sizeof name);
    printf("no, for %zu\n", sizeof name / sizeof name[0]);
    return 0;
}
