#include <assert.h>
#include <stdio.h>
#include <string.h>

struct format {
    const char *name;
    size_t length;
    unsigned char start[4];
};

static const struct format formats[] = {
    {"PNG picture", 4, {0x89, 'P', 'N', 'G'}},
    {"PDF document", 4, {'%', 'P', 'D', 'F'}},
    {"Linux program", 4, {0x7f, 'E', 'L', 'F'}},
    {"GIF picture", 3, {'G', 'I', 'F', 0}}
};

/* The name of the format, or "unknown". The position is at the start afterwards. */
static const char *detect(FILE *file)
{
    unsigned char bytes[4] = {0};
    size_t got = fread(bytes, 1, sizeof bytes, file);

    rewind(file);
    for (size_t i = 0; i < sizeof formats / sizeof formats[0]; i++) {
        if (got >= formats[i].length
            && memcmp(bytes, formats[i].start, formats[i].length) == 0) {
            return formats[i].name;
        }
    }
    return "unknown";
}

static void test(const void *data, size_t size, const char *expected)
{
    FILE *file = tmpfile();

    assert(file != NULL);
    fwrite(data, 1, size, file);
    rewind(file);
    assert(strcmp(detect(file), expected) == 0);
    assert(ftell(file) == 0);
    fclose(file);
}

int main(void)
{
    test("\x89PNG\r\n", 6, "PNG picture");
    test("%PDF-1.7", 8, "PDF document");
    test("GIF89a", 6, "GIF picture");
    test("\x7f" "EL", 3, "unknown");
    test("", 0, "unknown");
    printf("All tests passed.\n");
    return 0;
}
