#include <stdio.h>
#include <string.h>

int main(void)
{
    char line[32] = "";
    const char *parts[] = {"red", "green", "blue"};

    for (size_t i = 0; i < 3; i++) {
        /* + 2: one for the ; and one for the end mark */
        if (strlen(line) + strlen(parts[i]) + 2 <= sizeof line) {
            strcat(line, parts[i]);
            strcat(line, ";");
        }
    }
    printf("%s\n", line);
    return 0;
}
