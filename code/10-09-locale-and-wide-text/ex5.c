#include <locale.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <wchar.h>
#include <wctype.h>

enum { MAX_LETTERS = 200 };

static bool is_palindrome(const wchar_t *text, size_t length)
{
    size_t front = 0;
    size_t back = length;               /* one behind the last one */
    bool any = false;

    while (front < back) {
        wint_t a = (wint_t)text[front];
        wint_t b = (wint_t)text[back - 1];

        if (!iswalnum(a)) {
            front++;
        } else if (!iswalnum(b)) {
            back--;
        } else if (towlower(a) != towlower(b)) {
            return false;
        } else {
            any = true;
            front++;
            if (front < back) {
                back--;
            }
        }
    }
    return any;
}

int main(int argc, char *argv[])
{
    wchar_t text[MAX_LETTERS + 1] = L"";
    size_t length = (size_t)-1;

    if (setlocale(LC_ALL, "") != NULL && argc == 2) {
        length = mbstowcs(text, argv[1], MAX_LETTERS + 1);
    }
    if (length == (size_t)-1 || length > MAX_LETTERS) {
        fprintf(stderr, "Usage: ex5 TEXT\n");
        return 2;
    }
    if (!is_palindrome(text, length)) {
        printf("no palindrome\n");
        return 1;
    }
    printf("palindrome\n");
    return 0;
}
