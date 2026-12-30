#include <stdio.h>
#include <string.h>

enum { LONGEST_NAME = 7 };

static int command_parse(const char *text, size_t length)
{
    int number = 0;

    if (length < 4 || memcmp(text, "set ", 4) != 0) {
        return -1;
    }

    size_t i = 4;

    while (i < length && text[i] != '=') {
        i++;
    }

    size_t name_length = i - 4;

    if (i == length || name_length == 0 || name_length > LONGEST_NAME
        || text[4] == ' ' || i + 1 == length) {
        return -1;
    }
    for (i++; i < length; i++) {
        if (text[i] < '0' || text[i] > '9' || number > 9999) {
            return -1;
        }
        number = number * 10 + (text[i] - '0');
    }
    return number;
}

int main(void)
{
    static const struct {
        const char *text;
        int expected;
    } cases[] = {
        {"set volume=30", 30}, {"set a=0", 0}, {"set abcdefg=99999", 99999},
        {"set abcdefgh=1", -1}, {"set aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa=1", -1},
        {"set volume=", -1}, {"set volume", -1}, {"set =5", -1},
        {"set  =5", -1}, {"set a=3x", -1}, {"set a=100000", -1},
        {"set", -1}, {"", -1}, {"get a=1", -1},
    };
    int failures = 0;

    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        int got = command_parse(cases[i].text, strlen(cases[i].text));

        if (got != cases[i].expected) {
            printf("\"%s\": %d\n", cases[i].text, got);
            failures++;
        }
    }
    if (failures == 0) {
        printf("all tests passed\n");
    }
    return failures == 0 ? 0 : 1;
}
