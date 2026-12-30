#include <inttypes.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

enum { DIGITS = 10, MAX_SIZE = 20 };

/* Needs only <stddef.h> and <stdint.h>. */
static size_t number_to_text(int32_t number, char *out, size_t size)
{
    char digits[DIGITS] = "";
    uint32_t rest = number < 0 ? 0U - (uint32_t)number : (uint32_t)number;
    size_t count = 0;
    size_t used = 0;

    do {
        digits[count] = (char)('0' + rest % 10);
        count++;
        rest /= 10;
    } while (rest != 0);

    size_t needed = count + (number < 0 ? 1 : 0) + 1;

    if (needed > size) {
        if (size > 0) {
            out[0] = '\0';
        }
        return 0;
    }
    if (number < 0) {
        out[used] = '-';
        used++;
    }
    while (count > 0) {
        count--;
        out[used] = digits[count];
        used++;
    }
    out[used] = '\0';
    return used;
}

int main(void)
{
    int32_t number = 0;
    size_t size = 0;

    while (scanf("%" SCNd32 " %zu", &number, &size) == 2) {
        char text[MAX_SIZE] = "";

        if (size < 1 || size > MAX_SIZE) {
            printf("wrong size\n");
            continue;
        }

        size_t length = number_to_text(number, text, size);

        printf("%zu \"%s\"\n", length, text);
    }
    return 0;
}
