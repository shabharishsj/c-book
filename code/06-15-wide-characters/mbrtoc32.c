#include <locale.h>
#include <stdio.h>
#include <string.h>
#include <uchar.h>

int main(void)
{
    const char *text = "aë€";
    size_t left = strlen(text);
    mbstate_t state;

    setlocale(LC_ALL, "");
    memset(&state, 0, sizeof state);

    while (left > 0) {
        char32_t c = 0;
        size_t used = mbrtoc32(&c, text, left, &state);

        if (used == (size_t)-1 || used == (size_t)-2) {
            printf("not valid, or incomplete\n");
            return 1;
        }
        printf("U+%04X from %zu byte(s)\n", (unsigned int)c, used);
        text += used;
        left -= used;
    }
    return 0;
}
