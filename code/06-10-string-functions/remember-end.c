#include <stdio.h>
#include <string.h>

int main(void)
{
    char line[32] = "";
    size_t used = 0;
    const char *parts[] = {"red", "green", "blue"};

    for (size_t i = 0; i < 3; i++) {
        size_t length = strlen(parts[i]);

        if (used + length < sizeof line) {
            strcpy(line + used, parts[i]);
            used += length;
        }
    }
    printf("%s (%zu)\n", line, used);
    return 0;
}
