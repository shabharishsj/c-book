#include <assert.h>
#include <stdio.h>
#include <string.h>

static void join_lines(char *text)
{
    const char *read = text;
    char *write = text;

    while (*read != '\0') {
        if (read[0] == '\\' && read[1] == '\n') {
            read += 2;
        } else {
            *write = *read;
            write++;
            read++;
        }
    }
    *write = '\0';
}

static void test(const char *before, const char *after)
{
    char text[64] = "";

    assert(strlen(before) < sizeof text);
    strcpy(text, before);
    join_lines(text);
    assert(strcmp(text, after) == 0);
}

int main(void)
{
    test("abc", "abc");
    test("ab\\\ncd", "abcd");
    test("a\\b\nc", "a\\b\nc");
    test("x\\\n\\\ny\\", "xy\\");
    test("", "");
    printf("All tests passed.\n");
    return 0;
}
