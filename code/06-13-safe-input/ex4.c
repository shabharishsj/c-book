#include <assert.h>
#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

bool read_line(char *line, size_t size, bool *cut)
{
    *cut = false;
    if (fgets(line, (int)size, stdin) == NULL) {
        return false;
    }

    char *end = strchr(line, '\n');

    if (end != NULL) {
        *end = '\0';
        return true;
    }

    int c = getchar();

    while (c != '\n' && c != EOF) {
        *cut = true;
        c = getchar();
    }
    return true;
}

bool parse_double(const char *text, double low, double high, double *result)
{
    char *end = NULL;
    double n = strtod(text, &end);

    if (end == text) {
        return false;
    }
    while (isspace((unsigned char)*end)) {
        end++;
    }
    if (*end != '\0' || !(n >= low && n <= high)) {
        return false;
    }
    *result = n;
    return true;
}

static void test_parse_double(void)
{
    double x = 0.0;

    assert(parse_double("1.5", 0.0, 2.0, &x) && x == 1.5);
    assert(parse_double("  -2 ", -5.0, 5.0, &x) && x == -2.0);
    assert(parse_double("1e1", 0.0, 10.0, &x) && x == 10.0);
    assert(!parse_double("", 0.0, 1.0, &x));
    assert(!parse_double("abc", 0.0, 1.0, &x));
    assert(!parse_double("1.5x", 0.0, 2.0, &x));
    assert(!parse_double("3", 0.0, 2.0, &x));
    assert(!parse_double("nan", 0.0, 2.0, &x));
    assert(!parse_double("inf", 0.0, 2.0, &x));
}

int main(void)
{
    char line[64] = "";
    bool cut = false;
    double celsius = 0.0;

    test_parse_double();

    printf("Celsius: ");
    if (!read_line(line, sizeof line, &cut) || cut
        || !parse_double(line, -50.0, 60.0, &celsius)) {
        printf("Not usable.\n");
        return 1;
    }
    printf("%.1f F\n", celsius * 9.0 / 5.0 + 32.0);
    return 0;
}
