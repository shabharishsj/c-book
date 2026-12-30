#include <assert.h>
#include <stdio.h>

size_t text_length(const char text[])
{
    size_t n = 0;

    while (text[n] != '\0') {
        n++;
    }
    return n;
}

int main(void)
{
    char name[20] = "Anna";

    assert(text_length("") == 0);
    assert(text_length("a") == 1);
    printf("length %zu, array %zu\n", text_length(name), sizeof name);
    return 0;
}
