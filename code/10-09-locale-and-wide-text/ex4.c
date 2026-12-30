#include <locale.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

enum { LINE_SIZE = 80, WIDTH = 10 };

static void print_row(wchar_t *name, size_t letters)
{
    int shown = (int)letters;

    if (shown > WIDTH) {
        name[WIDTH - 1] = L'…';
        name[WIDTH] = L'\0';
        shown = WIDTH;
    }
    printf("%ls%*s |%3zu\n", name, WIDTH - shown, "", letters);
}

int main(void)
{
    char line[LINE_SIZE] = "";
    wchar_t name[LINE_SIZE] = L"";

    if (setlocale(LC_ALL, "") == NULL) {
        fprintf(stderr, "language not installed\n");
        return 1;
    }
    for (int number = 1; fgets(line, sizeof line, stdin) != NULL; number++) {
        line[strcspn(line, "\r\n")] = '\0';
        if (line[0] == '\0') {
            continue;
        }

        size_t letters = mbstowcs(name, line, LINE_SIZE);

        if (letters == (size_t)-1) {
            fprintf(stderr, "line %d: not valid\n", number);
            continue;
        }
        print_row(name, letters);
    }
    return 0;
}
