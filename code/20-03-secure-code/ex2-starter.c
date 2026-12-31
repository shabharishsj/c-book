#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

struct setting {
    char name[9];
    int value;
};

/* *s is changed only if the function returns true. */
static bool parse_setting(const char *text, struct setting *s)
{
    /* replace this first attempt. It accepts far too much. */
    return sscanf(text, "%8[a-z]=%d", s->name, &s->value) == 2;
}

int main(void)
{
    struct setting s = {"old", 1};

    assert(!parse_setting("", &s));
    assert(!parse_setting("=21", &s));
    assert(!parse_setting("heat", &s));
    assert(!parse_setting("heat=", &s));
    assert(!parse_setting("heat=-7", &s));
    assert(!parse_setting("heat= 21", &s));
    assert(!parse_setting("heat=21 ", &s));
    assert(!parse_setting("heat=21;reboot", &s));
    assert(!parse_setting("heat=0021", &s));
    assert(!parse_setting("heat=31", &s));
    assert(!parse_setting("heat=4", &s));
    assert(!parse_setting("Heat=21", &s));
    assert(!parse_setting("verylongname=21", &s));
    assert(strcmp(s.name, "old") == 0 && s.value == 1);
    assert(parse_setting("heat=21", &s));
    assert(strcmp(s.name, "heat") == 0 && s.value == 21);
    assert(parse_setting("maximum=030", &s));
    assert(strcmp(s.name, "maximum") == 0 && s.value == 30);
    printf("All tests passed.\n");
    return 0;
}
