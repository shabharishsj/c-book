#include <stdio.h>

int main(void)
{
    const int values[] = {3, 14, 159, 26};
    char line[64] = "";
    size_t used = 0;

    for (int i = 0; i < 4; i++) {
        int n = snprintf(line + used, sizeof line - used, "%s%d", i > 0 ? ", " : "", values[i]);

        if (n < 0 || (size_t)n >= sizeof line - used) {
            break;    /* full */
        }
        used += (size_t)n;
    }
    printf("[%s] %zu\n", line, used);
    return 0;
}
