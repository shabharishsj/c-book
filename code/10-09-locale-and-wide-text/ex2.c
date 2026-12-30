#include <assert.h>
#include <stdio.h>
#include <string.h>

/* 1234567 with '.' becomes "1.234.567". out has room for at least 16. */
static void format_number(char *out, unsigned n, char separator)
{
    char digits[12] = "";
    int length = snprintf(digits, sizeof digits, "%u", n);

    for (int i = 0; i < length; i++) {
        if (i > 0 && (length - i) % 3 == 0) {
            *out++ = separator;
        }
        *out++ = digits[i];
    }
    *out = '\0';
}

int main(void)
{
    char text[16] = "";

    format_number(text, 0, ',');
    assert(strcmp(text, "0") == 0);
    format_number(text, 999, ',');
    assert(strcmp(text, "999") == 0);
    format_number(text, 1000, '.');
    assert(strcmp(text, "1.000") == 0);
    format_number(text, 1234567, '.');
    assert(strcmp(text, "1.234.567") == 0);
    format_number(text, 4294967295u, ',');
    assert(strcmp(text, "4,294,967,295") == 0);
    printf("All tests passed.\n");
    return 0;
}
