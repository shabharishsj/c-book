#include <assert.h>
#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

bool parse_yes_no(const char *text, bool *answer)
{
    char small[4] = "";
    size_t length = strlen(text);

    if (length >= sizeof small) {
        return false;
    }
    for (size_t i = 0; i < length; i++) {
        small[i] = (char)tolower((unsigned char)text[i]);
    }

    if (strcmp(small, "y") == 0 || strcmp(small, "yes") == 0) {
        *answer = true;
        return true;
    }
    if (strcmp(small, "n") == 0 || strcmp(small, "no") == 0) {
        *answer = false;
        return true;
    }
    return false;
}

int main(void)
{
    bool answer = false;

    assert(parse_yes_no("yes", &answer) && answer);
    assert(parse_yes_no("N", &answer) && !answer);
    assert(parse_yes_no("Y", &answer) && answer);
    assert(parse_yes_no("No", &answer) && !answer);
    assert(!parse_yes_no("yesterday", &answer));
    assert(!parse_yes_no("", &answer));
    assert(!parse_yes_no("maybe", &answer));
    printf("All tests passed.\n");
    return 0;
}
