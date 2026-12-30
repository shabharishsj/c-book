#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "ex2-texts.h"

int main(void)
{
    char a[] = "  hello world \n";
    char b[] = " \t ";
    char c[] = "x";

    assert(strcmp(texts_trim(a), "hello world") == 0);
    assert(a[0] == 'h');
    assert(strcmp(texts_trim(b), "") == 0);
    assert(strcmp(texts_trim(c), "x") == 0);
    assert(texts_count("banana", 'a') == 3);
    assert(texts_count("", 'a') == 0);
    printf("All tests passed.\n");
    return 0;
}
