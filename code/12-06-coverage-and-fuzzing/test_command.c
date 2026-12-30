#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "command.h"

static int parse(const char *text)
{
    return command_parse(text, strlen(text));
}

int main(void)
{
    assert(parse("set volume=30") == 30);
    assert(parse("set light=0") == 0);
    assert(parse("get volume") == -1);
    printf("all tests passed\n");
    return 0;
}
