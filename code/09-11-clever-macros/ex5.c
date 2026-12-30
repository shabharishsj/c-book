#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* X(name, sign, expression with a and b) */
#define OPERATIONS(X)       \
    X(add, "+", a + b)      \
    X(subtract, "-", a - b) \
    X(multiply, "*", a * b) \
    X(power, "^", power_of(a, b))

static long power_of(long base, long exponent)
{
    long result = exponent < 0 ? 0 : 1;

    for (long i = 0; i < exponent; i++) {
        result *= base;
    }
    return result;
}

/* creates op_add(a, b) and so on */
#define AS_FUNCTION(name, sign, expression)      \
    static long op_ ## name(long a, long b)      \
    {                                            \
        return expression;                       \
    }

OPERATIONS(AS_FUNCTION)

#define AS_ENTRY(name, sign, expression) {sign, #name, op_ ## name},
#define AS_HELP(name, sign, expression) " " sign " (" #name ")"

static const struct {
    const char *sign;
    const char *name;
    long (*run)(long a, long b);
} operations[] = { OPERATIONS(AS_ENTRY) };

static bool parse_long(const char *text, long *result)
{
    char *end = NULL;

    errno = 0;
    *result = strtol(text, &end, 10);
    return end != text && *end == '\0' && errno == 0;
}

int main(int argc, char *argv[])
{
    long a = 0;
    long b = 0;

    if (argc == 4 && parse_long(argv[1], &a) && parse_long(argv[3], &b)) {
        for (size_t i = 0; i < sizeof operations / sizeof operations[0]; i++) {
            if (strcmp(operations[i].sign, argv[2]) == 0) {
                printf("%ld %s %ld = %ld\n", a, operations[i].name, b,
                       operations[i].run(a, b));
                return 0;
            }
        }
    }
    fprintf(stderr, "use one of:" OPERATIONS(AS_HELP) "\n");
    return 1;
}
