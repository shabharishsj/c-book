#include <stdio.h>

static const char poem[] =
#include "poem.txt"
;

int main(void)
{
    fputs(poem, stdout);
    return 0;
}
