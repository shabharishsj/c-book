#include <assert.h>
#include <stdio.h>
#include <string.h>

static void join_lines(char *text)
{
    /* your code here */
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
