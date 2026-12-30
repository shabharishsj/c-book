#include <ctype.h>
#include <setjmp.h>
#include <stdbool.h>
#include <stdio.h>

static jmp_buf place;
static const char *message;
static const char *next;                /* the next character of the text */

/* Never returns. */
_Noreturn static void fail(const char *text)
{
    /* your code here */
    message = text;
    while (true) {
    }
}

static int sum(void);

static int factor(void)
{
    if (*next == '(') {
        next++;

        int value = sum();

        if (*next != ')') {
            fail("bracket missing");
        }
        next++;
        return value;
    }
    if (!isdigit((unsigned char)*next)) {
        fail("number expected");
    }
    return *next++ - '0';               /* only one digit */
}

static int product(void)
{
    int value = factor();

    while (*next == '*') {
        next++;
        value *= factor();
    }
    return value;
}

static int sum(void)
{
    int value = product();

    while (*next == '+') {
        next++;
        value += product();
    }
    return value;
}

static bool calculate(const char *text, int *result)
{
    /* your code here */
    next = text;
    *result = 0;
    message = "not finished";
    return false;
}

int main(void)
{
    const char *const texts[] = {"2+3*4", "(2+3)*4", "2+", "((1+2)*3", "2*x", "5 5"};

    for (int i = 0; i < 6; i++) {
        int result = 0;

        if (calculate(texts[i], &result)) {
            printf("%s = %d\n", texts[i], result);
        } else {
            printf("%s: %s\n", texts[i], message);
        }
    }
    return 0;
}
