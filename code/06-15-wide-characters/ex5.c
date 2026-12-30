#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

static size_t bytes_in_character(unsigned char first)
{
    if (first < 0x80U) {
        return 1;
    }
    if ((first & 0xE0U) == 0xC0U) {
        return 2;
    }
    if ((first & 0xF0U) == 0xE0U) {
        return 3;
    }
    return (first & 0xF8U) == 0xF0U ? 4 : 0;
}

static bool is_ascii(const unsigned char *data, size_t size)
{
    for (size_t i = 0; i < size; i++) {
        if (data[i] >= 0x80U) {
            return false;
        }
    }
    return true;
}

static bool is_utf8(const unsigned char *data, size_t size)
{
    size_t i = 0;

    while (i < size) {
        size_t n = bytes_in_character(data[i]);

        if (n == 0 || n > size - i) {
            return false;
        }
        for (size_t k = 1; k < n; k++) {
            if ((data[i + k] & 0xC0U) != 0x80U) {
                return false;
            }
        }
        i += n;
    }
    return true;
}

static bool begins_with(const unsigned char *data, size_t size, const char *mark, size_t length)
{
    return size >= length && memcmp(data, mark, length) == 0;
}

const char *guess(const unsigned char *data, size_t size)
{
    if (begins_with(data, size, "\xef\xbb\xbf", 3)) {
        return "UTF-8 with BOM";
    }
    if (begins_with(data, size, "\xff\xfe", 2)) {
        return "UTF-16 little endian";
    }
    if (begins_with(data, size, "\xfe\xff", 2)) {
        return "UTF-16 big endian";
    }
    if (is_ascii(data, size)) {
        return "ASCII";
    }
    return is_utf8(data, size) ? "UTF-8" : "something else";
}

int main(void)
{
    const unsigned char app[] = "this app can break";
    const unsigned char zoe[] = "Zoë";
    const unsigned char bom[] = {0xEF, 0xBB, 0xBF, 'a'};
    const unsigned char little[] = {0xFF, 0xFE, 'a', 0};
    const unsigned char big[] = {0xFE, 0xFF, 0, 'a'};
    const unsigned char old[] = {'Z', 'o', 0xEB};

    printf("%s\n", guess(app, sizeof app - 1));
    printf("%s\n", guess(zoe, sizeof zoe - 1));
    printf("%s\n", guess(bom, sizeof bom));
    printf("%s\n", guess(little, sizeof little));
    printf("%s\n", guess(big, sizeof big));
    printf("%s\n", guess(old, sizeof old));
    assert(strcmp(guess(zoe, 3), "something else") == 0);    /* cut off */
    return 0;
}
