#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

/* 1 to 20 characters: letters, digits, '-' and '_'. */
static bool is_log_name(const char *name)
{
    size_t length = strlen(name);

    if (length < 1 || length > 20) {
        return false;
    }
    for (size_t i = 0; i < length; i++) {
        unsigned char c = (unsigned char)name[i];

        if (!isalnum(c) && c != '-' && c != '_') {
            return false;
        }
    }
    return true;
}

int main(void)
{
    const char *names[] = {"may-2026", "../passwords", "....//passwords", ""};

    for (int i = 0; i < 4; i++) {
        printf("\"%s\": %s\n", names[i], is_log_name(names[i]) ? "ok" : "refused");
    }
    return 0;
}
