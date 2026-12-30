#include <assert.h>
#include <stdbool.h>
#include <stdio.h>

enum { MAX = 10, WIDTH = 16 };

int compare_texts(const char a[], const char b[])
{
    size_t i = 0;

    while (a[i] != '\0' && a[i] == b[i]) {
        i++;
    }
    return (unsigned char)a[i] - (unsigned char)b[i];
}

void copy_text(char to[], size_t size, const char from[])
{
    size_t i = 0;

    assert(size > 0);
    while (from[i] != '\0' && i < size - 1) {
        to[i] = from[i];
        i++;
    }
    to[i] = '\0';
}

void swap_rows(char list[][WIDTH], size_t a, size_t b)
{
    char kept[WIDTH] = "";

    copy_text(kept, WIDTH, list[a]);
    copy_text(list[a], WIDTH, list[b]);
    copy_text(list[b], WIDTH, kept);
}

void sort_names(char list[][WIDTH], size_t count)
{
    for (size_t i = 0; i < count; i++) {
        size_t first = i;

        for (size_t k = i + 1; k < count; k++) {
            if (compare_texts(list[k], list[first]) < 0) {
                first = k;
            }
        }
        if (first != i) {
            swap_rows(list, i, first);
        }
    }
}

int main(void)
{
    char names[MAX][WIDTH] = {""};
    char word[WIDTH] = "";
    size_t count = 0;

    printf("Names (end to finish): ");
    while (count < MAX && scanf("%15s", word) == 1 && compare_texts(word, "end") != 0) {
        copy_text(names[count], WIDTH, word);
        count++;
    }

    sort_names(names, count);
    for (size_t i = 0; i < count; i++) {
        printf("%s\n", names[i]);
    }
    return 0;
}
