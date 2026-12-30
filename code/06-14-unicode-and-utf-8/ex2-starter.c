#include <assert.h>
#include <stdio.h>

int bytes_in_character(char first)
{
    return 0;
}

int main(void)
{
    const char *text = "aë€😀";

    assert(bytes_in_character('A') == 1);
    assert(bytes_in_character('\0') == 1);
    assert(bytes_in_character(text[1]) == 2);
    assert(bytes_in_character(text[2]) == 0);
    assert(bytes_in_character(text[3]) == 3);
    assert(bytes_in_character(text[6]) == 4);
    assert(bytes_in_character('\xff') == 0);
    printf("All tests passed.\n");
    return 0;
}
