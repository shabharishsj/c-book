#include <assert.h>
#include <stdio.h>

const char *find_char(const char *text, char wanted)
{
    return NULL;
}

int main(void)
{
    const char *mail = "ada@example.org";
    const char *at = find_char(mail, '@');

    assert(find_char(mail, '#') == NULL);
    assert(find_char("", 'x') == NULL);
    assert(at != NULL);
    printf("%td characters in front, then %s\n", at - mail, at + 1);
    return 0;
}
