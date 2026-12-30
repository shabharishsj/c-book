#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

static bool is_true(const char *value)
{
    static const char *const no[] = {"0", "OFF", "NO", "FALSE", "N", ""};

    for (size_t i = 0; i < sizeof no / sizeof no[0]; i++) {
        if (strcmp(value, no[i]) == 0) {
            return false;
        }
    }
    return true;
}

int main(void)
{
    const char *values[] = {"ON", "OFF", "off", "2"};

    for (int i = 0; i < 4; i++) {
        printf("%s: %s\n", values[i], is_true(values[i]) ? "true" : "false");
    }
    return 0;
}
