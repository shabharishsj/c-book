#include <locale.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { COUNT = 5 };

static int by_bytes(const void *a, const void *b)
{
    return strcmp(*(const char *const *)a, *(const char *const *)b);
}

static int by_language(const void *a, const void *b)
{
    return strcoll(*(const char *const *)a, *(const char *const *)b);
}

static void show(const char *label, const char **words)
{
    printf("%-9s", label);
    for (int i = 0; i < COUNT; i++) {
        printf(" %s", words[i]);
    }
    printf("\n");
}

int main(void)
{
    const char *words[COUNT] = {"Zebra", "apfel", "Äpfel", "Birne", "zoo"};

    if (setlocale(LC_ALL, "") == NULL) {
        return 1;
    }
    qsort(words, COUNT, sizeof words[0], by_bytes);
    show("strcmp:", words);
    qsort(words, COUNT, sizeof words[0], by_language);
    show("strcoll:", words);
    return 0;
}
