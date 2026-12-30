#include <stdbool.h>
#include <stdio.h>
#include <string.h>

bool is_continuation(char c)
{
    return ((unsigned char)c & 0xC0U) == 0x80U;
}

size_t count_code_points(const char *text)
{
    size_t count = 0;

    for (; *text != '\0'; text++) {
        if (!is_continuation(*text)) {
            count++;
        }
    }
    return count;
}

int main(void)
{
    const char *texts[] = {"Zoe", "Zoë", "李白", "5 €"};

    for (size_t i = 0; i < 4; i++) {
        printf("%zu bytes, %zu characters: %s\n",
               strlen(texts[i]), count_code_points(texts[i]), texts[i]);
    }
    return 0;
}
