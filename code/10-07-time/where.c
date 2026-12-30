#include <stdio.h>
#include <time.h>

int main(void)
{
    time_t moment = 1800000000;
    const struct tm *here = localtime(&moment);
    char text[40] = "";

    if (here == NULL || strftime(text, sizeof text, "%Y-%m-%d %H:%M %Z", here) == 0) {
        return 1;
    }
    printf("%s\n", text);
    return 0;
}
