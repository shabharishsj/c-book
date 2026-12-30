#include <stdio.h>
#include <string.h>
#include <wchar.h>

int main(void)
{
    const char a[] = "née";
    const wchar_t b[] = L"née";

    printf("%zu %zu\n", strlen(a), sizeof a);
    printf("%zu %zu\n", wcslen(b), sizeof b);
    printf("%d\n", b[2] == L'e');
    printf("%d\n", a[3] == 'e');
    return 0;
}
