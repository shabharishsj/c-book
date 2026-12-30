#include <stdio.h>

size_t words_for(size_t bytes)
{
    size_t size = (bytes + 8 + 15) / 16 * 16;

    return size < 32 ? 32 : size;
}

int main(void)
{
    printf("%zu %zu %zu %zu\n", words_for(1), words_for(8), words_for(9), words_for(100));
    return 0;
}
