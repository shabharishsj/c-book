#include <stdio.h>
#include <uchar.h>

int main(void)
{
    const char8_t word[] = u8"né";

    for (size_t i = 0; word[i] != 0; i++) {
        printf("%d ", word[i]);
    }
    printf("\n%s\n", (const char *)word);
    return 0;
}
