#include <stdio.h>

size_t words_for(size_t bytes)
{
    return 1 + (bytes + 7) / 8;
}

int main(void)
{
    printf("%zu %zu %zu %zu\n", words_for(1), words_for(8), words_for(9), words_for(100));
    return 0;
}
