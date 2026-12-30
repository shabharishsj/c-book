#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>

/* The finished text, in memory from malloc. The caller frees it. */
__attribute__((format(printf, 1, 2)))
static char *new_text(const char *format, ...)
{
    va_list args;
    va_list again;

    va_start(args, format);
    va_copy(again, args);

    int length = vsnprintf(NULL, 0, format, args);
    char *text = length < 0 ? NULL : malloc((size_t)length + 1);

    if (text != NULL) {
        vsnprintf(text, (size_t)length + 1, format, again);
    }
    va_end(again);
    va_end(args);
    return text;
}

int main(void)
{
    char *text = new_text("%s has %d messages", "Ada", 12);

    if (text == NULL) {
        return 1;
    }
    printf("[%s]\n", text);
    free(text);
    return 0;
}
