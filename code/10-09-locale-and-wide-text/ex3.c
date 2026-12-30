#include <locale.h>
#include <stdio.h>
#include <stdlib.h>
#include <wchar.h>
#include <wctype.h>

enum { NAME_SIZE = 40 };

int main(int argc, char *argv[])
{
    wchar_t name[NAME_SIZE] = L"";

    if (argc != 2) {
        fprintf(stderr, "Usage: ex3 NAME\n");
        return 2;
    }
    if (setlocale(LC_ALL, "") == NULL) {
        fprintf(stderr, "language not installed\n");
        return 1;
    }

    size_t length = mbstowcs(name, argv[1], NAME_SIZE);

    if (length == (size_t)-1 || length >= NAME_SIZE) {
        fprintf(stderr, "not usable\n");
        return 1;
    }
    for (size_t i = 0; i < length; i++) {
        name[i] = (wchar_t)towupper((wint_t)name[i]);
    }
    printf("HELLO, %ls! (%zu letters)\n", name, length);
    return 0;
}
