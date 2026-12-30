#include <stdio.h>

int main(void)
{
    double value = 0.1 + 0.2;
    double back = 0.0;
    char text[40] = "";

    snprintf(text, sizeof text, "%f", value);
    if (sscanf(text, "%lf", &back) == 1) {
        printf("%s: %s\n", text, back == value ? "the same" : "changed");
    }
    snprintf(text, sizeof text, "%.17g", value);
    if (sscanf(text, "%lf", &back) == 1) {
        printf("%s: %s\n", text, back == value ? "the same" : "changed");
    }
    return 0;
}
