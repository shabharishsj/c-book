#include <stdbool.h>
#include <stdio.h>

enum { COUNT = 5 };

size_t text_length(const char *text)
{
    size_t n = 0;

    while (text[n] != '\0') {
        n++;
    }
    return n;
}

int compare_texts(const char *a, const char *b)
{
    while (*a != '\0' && *a == *b) {
        a++;
        b++;
    }
    return (unsigned char)*a - (unsigned char)*b;
}

bool comes_before(const char *a, const char *b, bool by_length)
{
    if (by_length && text_length(a) != text_length(b)) {
        return text_length(a) < text_length(b);
    }
    return compare_texts(a, b) < 0;
}

void swap_texts(const char **a, const char **b)
{
    const char *kept = *a;

    *a = *b;
    *b = kept;
}

void sort_texts(const char *list[], size_t count, bool by_length)
{
    for (size_t i = 0; i < count; i++) {
        size_t first = i;

        for (size_t k = i + 1; k < count; k++) {
            if (comes_before(list[k], list[first], by_length)) {
                first = k;
            }
        }
        swap_texts(&list[i], &list[first]);
    }
}

void print_all(const char *title, const char *list[], size_t count)
{
    printf("%-9s", title);
    for (size_t i = 0; i < count; i++) {
        printf(" %s", list[i]);
    }
    printf("\n");
}

int main(void)
{
    const char *fruit[COUNT] = {"pear", "fig", "banana", "kiwi", "apple"};
    const char *sorted[COUNT] = {NULL};

    for (size_t i = 0; i < COUNT; i++) {
        sorted[i] = fruit[i];
    }

    sort_texts(sorted, COUNT, false);
    print_all("alphabet:", sorted, COUNT);
    sort_texts(sorted, COUNT, true);
    print_all("length:", sorted, COUNT);
    print_all("original:", fruit, COUNT);
    return 0;
}
