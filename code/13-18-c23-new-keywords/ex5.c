#include <ctype.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>

/* The value of a digit, or 99 if it is none. */
static unsigned int digit_value(char c)
{
    if (isdigit((unsigned char)c)) {
        return (unsigned int)(c - '0');
    }
    if (isxdigit((unsigned char)c)) {
        return (unsigned int)(tolower((unsigned char)c) - 'a') + 10;
    }
    return 99;
}

static bool read_number(const char *text, unsigned long long *result)
{
    unsigned int base = 10;
    bool after_digit = false;
    unsigned long long value = 0;

    if (text[0] == '0' && (text[1] == 'x' || text[1] == 'X')) {
        base = 16;
        text += 2;
    } else if (text[0] == '0' && (text[1] == 'b' || text[1] == 'B')) {
        base = 2;
        text += 2;
    } else if (text[0] == '0') {
        base = 8;
    }

    for (; *text != '\0'; text++) {
        if (*text == '\'') {
            if (!after_digit) {
                return false;
            }
            after_digit = false;
            continue;
        }

        unsigned int digit = digit_value(*text);

        if (digit >= base || value > (ULLONG_MAX - digit) / base) {
            return false;
        }
        value = value * base + digit;
        after_digit = true;
    }
    *result = value;
    return after_digit;
}

int main(void)
{
    char line[100] = {};

    while (fgets(line, sizeof line, stdin) != nullptr) {
        unsigned long long value = 0;

        line[strcspn(line, "\n")] = '\0';
        if (read_number(line, &value)) {
            printf("%llu\n", value);
        } else {
            printf("wrong\n");
        }
    }
    return 0;
}
