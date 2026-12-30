#include <assert.h>
#include <stdbool.h>
#include <stdio.h>

/* Copies as much as fits. to always has an end mark afterwards.
   `to` is the target, and size is the size of this array in bytes. It must be above 0.
   Hands back false if something had to be cut off. */
bool copy_text(char to[], size_t size, const char from[])
{
    size_t i = 0;

    assert(size > 0);
    while (from[i] != '\0' && i < size - 1) {
        to[i] = from[i];
        i++;
    }
    to[i] = '\0';
    return from[i] == '\0';
}

int main(void)
{
    char small[6] = "";

    printf("%d ", copy_text(small, sizeof small, "Anna"));
    printf("[%s]\n", small);
    printf("%d ", copy_text(small, sizeof small, "Peter"));
    printf("[%s]\n", small);
    printf("%d ", copy_text(small, sizeof small, "Christopher"));
    printf("[%s]\n", small);
    return 0;
}
