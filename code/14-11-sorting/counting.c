#include <stdio.h>
#include <string.h>

static void sort_bytes(unsigned char *bytes, size_t n)
{
    size_t times[256] = {0};
    size_t place = 0;

    for (size_t i = 0; i < n; i++) {
        times[bytes[i]]++;
    }
    for (int value = 0; value < 256; value++) {
        memset(bytes + place, value, times[value]);
        place += times[value];
    }
}

int main(void)
{
    unsigned char text[] = "sorting without comparing";

    sort_bytes(text, strlen((const char *)text));
    printf("[%s]\n", (const char *)text);
    return 0;
}
