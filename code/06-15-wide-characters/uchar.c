#include <stdio.h>
#include <uchar.h>

int main(void)
{
    const char16_t sixteen[] = u"a😀";
    const char32_t thirty_two[] = U"a😀";

    printf("UTF-16: %zu elements:", sizeof sixteen / sizeof sixteen[0] - 1);
    for (size_t i = 0; sixteen[i] != 0; i++) {
        printf(" %04x", (unsigned int)sixteen[i]);
    }
    printf("\nUTF-32: %zu elements:", sizeof thirty_two / sizeof thirty_two[0] - 1);
    for (size_t i = 0; thirty_two[i] != 0; i++) {
        printf(" %x", (unsigned int)thirty_two[i]);
    }
    printf("\n");
    return 0;
}
