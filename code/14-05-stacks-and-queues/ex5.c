#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

enum { DEPTH = 100 };           /* a line is shorter, so both stacks have room */

struct state {
    long numbers[DEPTH];
    int number_count;
    char signs[DEPTH];
    int sign_count;
};

static int strength(char sign)
{
    switch (sign) {
    case '*': return 2;
    case '+':
    case '-': return 1;
    default:  return 0;         /* the opening bracket */
    }
}

static void carry_out_top(struct state *s)
{
    long right = s->numbers[--s->number_count];
    long *left = &s->numbers[s->number_count - 1];

    switch (s->signs[--s->sign_count]) {
    case '*': *left *= right; break;
    case '+': *left += right; break;
    default:  *left -= right; break;
    }
}

static bool calculate(const char *p, long *result)
{
    struct state s = {.number_count = 0};
    bool number_expected = true;

    for (; *p != '\0'; p++) {
        if (isspace((unsigned char)*p)) {
            continue;
        }
        if (number_expected && isdigit((unsigned char)*p)) {
            char *end = NULL;

            s.numbers[s.number_count++] = strtol(p, &end, 10);
            p = end - 1;
            number_expected = false;
        } else if (number_expected && *p == '(') {
            s.signs[s.sign_count++] = '(';
        } else if (!number_expected && *p == ')') {
            while (s.sign_count > 0 && s.signs[s.sign_count - 1] != '(') {
                carry_out_top(&s);
            }
            if (s.sign_count == 0) {
                return false;
            }
            s.sign_count--;
        } else if (!number_expected && strength(*p) > 0) {
            while (s.sign_count > 0
                   && strength(s.signs[s.sign_count - 1]) >= strength(*p)) {
                carry_out_top(&s);
            }
            s.signs[s.sign_count++] = *p;
            number_expected = true;
        } else {
            return false;
        }
    }
    if (number_expected) {
        return false;
    }
    while (s.sign_count > 0) {
        if (s.signs[s.sign_count - 1] == '(') {
            return false;
        }
        carry_out_top(&s);
    }
    *result = s.numbers[0];
    return true;
}

int main(void)
{
    char line[100] = "";

    while (fgets(line, sizeof line, stdin) != NULL) {
        long result = 0;

        if (calculate(line, &result)) {
            printf("%ld\n", result);
        } else {
            printf("error\n");
        }
    }
    return 0;
}
