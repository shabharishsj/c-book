#include <assert.h>
#include <stdio.h>

int count_words(const char *text)
{
    int count = 0;

    while (*text != '\0') {
        while (*text == ' ') {
            text++;
        }
        if (*text != '\0') {
            count++;
        }
        while (*text != ' ' && *text != '\0') {
            text++;
        }
    }
    return count;
}

int main(void)
{
    assert(count_words("") == 0);
    assert(count_words("   ") == 0);
    assert(count_words("one") == 1);
    assert(count_words("  two words ") == 2);
    assert(count_words("a b c") == 3);
    printf("All tests passed.\n");
    return 0;
}
