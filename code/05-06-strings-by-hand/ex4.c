#include <assert.h>
#include <stdbool.h>
#include <stdio.h>

bool append_text(char to[], size_t size, const char more[])
{
    size_t end = 0;
    size_t i = 0;

    while (to[end] != '\0') {
        end++;
    }
    assert(end < size);

    while (more[i] != '\0' && end < size - 1) {
        to[end] = more[i];
        end++;
        i++;
    }
    to[end] = '\0';
    return more[i] == '\0';
}

int main(void)
{
    char full[5] = "ab";
    char short_one[4] = "ab";
    char name[13] = "Ada";

    assert(append_text(full, sizeof full, "cd"));
    assert(full[3] == 'd' && full[4] == '\0');
    assert(!append_text(short_one, sizeof short_one, "cd"));
    assert(short_one[2] == 'c' && short_one[3] == '\0');

    bool ok = append_text(name, sizeof name, " ") && append_text(name, sizeof name, "Lovelace");
    assert(ok);
    printf("%s\n", name);
    return 0;
}
