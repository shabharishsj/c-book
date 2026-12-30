#include <assert.h>
#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

bool parse_yes_no(const char *text, bool *answer)
{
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
