#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* text must have room for text_size characters. */
static bool read_message(const uint8_t *in, size_t size, char *text, size_t text_size)
{
    if (size < 2 || in[0] != 'M') {
        return false;
    }

    size_t length = in[1];

    if (length != size - 2 || length >= text_size) {
        return false;
    }
    memcpy(text, in + 2, length);
    text[length] = '\0';
    return true;
}

static void test(const char *name, const void *data, size_t size)
{
    char text[8] = "";

    if (read_message(data, size, text, sizeof text)) {
        printf("%s: \"%s\"\n", name, text);
    } else {
        printf("%s: refused\n", name);
    }
}

int main(void)
{
    test("good", "M\x05Hello", 7);
    test("empty", "", 0);
    test("too short", "M\x05Hel", 5);
    test("too long for us", "M\x0aHelloHello", 12);
    return 0;
}
