#include <stddef.h>
#include "say.h"

int main(void)
{
    say_number("int      ", sizeof(int));
    say_number("long     ", sizeof(long));
    say_number("pointer  ", sizeof(void *));
    say_number("size_t   ", sizeof(size_t));
    say_number("wchar_t  ", sizeof(wchar_t));
    say(((char)-1 < 0) ? "char is signed\n" : "char is unsigned\n");
    say_number("enum     ", sizeof(enum { SMALL }));
    return 0;
}
