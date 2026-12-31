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
    size_t letters = strspn(text, "abcdefghijklmnopqrstuvwxyz");

    if (letters < 1 || letters > 8 || text[letters] != '=') {
        return false;
    }

    const char *number = text + letters + 1;
    size_t digits = strspn(number, "0123456789");

    if (digits < 1 || digits > 3 || number[digits] != '\0') {
        return false;
    }

    int value = 0;

    for (size_t i = 0; i < digits; i++) {
        value = value * 10 + (number[i] - '0');
    }
    if (value < 5 || value > 30) {
        return false;
    }
    memcpy(s->name, text, letters);
    s->name[letters] = '\0';
    s->value = value;
    return true;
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
