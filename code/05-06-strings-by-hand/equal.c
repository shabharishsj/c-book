#include <assert.h>
#include <stdbool.h>
#include <stdio.h>

bool same_text(const char a[], const char b[])
{
    size_t i = 0;

    while (a[i] != '\0' && a[i] == b[i]) {
        i++;
    }
    return a[i] == b[i];
}

int main(void)
{
    assert(same_text("cat", "cat"));
    assert(!same_text("cat", "car"));
    assert(!same_text("cat", "cats"));
    assert(!same_text("cats", "cat"));
    assert(same_text("", ""));
    assert(!same_text("", "x"));
    printf("All tests passed.\n");
    return 0;
}
