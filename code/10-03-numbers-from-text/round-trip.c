#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    double x = 0.1 + 0.2;
    const char *const formats[] = {"%g", "%.15g", "%.17g", "%a"};

    for (int i = 0; i < 4; i++) {
        char text[40] = "";

        switch (i) {
        case 0: snprintf(text, sizeof text, "%g", x); break;
        case 1: snprintf(text, sizeof text, "%.15g", x); break;
        case 2: snprintf(text, sizeof text, "%.17g", x); break;
        default: snprintf(text, sizeof text, "%a", x); break;
        }
        printf("%-6s %-22s %s\n", formats[i], text,
               strtod(text, NULL) == x ? "same value" : "different value");
    }
    return 0;
}
