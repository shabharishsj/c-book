#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <wchar.h>
#include <wctype.h>

int main(int argc, char *argv[])
{
    wchar_t name[40] = L"";

    if (argc != 2) {
        fprintf(stderr, "Usage: ex3 NAME\n");
        return 2;
    }

    size_t length = mbstowcs(name, argv[1], sizeof name);

    for (size_t i = 0; name[i] != L'\0'; i++) {
        name[i] = (wchar_t)toupper((unsigned char)name[i]);
    }
    printf("HELLO, %ls! (%zu letters)\n", name, length);
    return 0;
}
