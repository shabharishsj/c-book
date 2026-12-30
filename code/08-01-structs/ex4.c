#include <stdio.h>

enum { MAX = 20 };

struct book {
    char title[31];
    int year;
    int pages;
};

int main(void)
{
    struct book books[MAX] = {0};
    struct book b = {0};
    int count = 0;
    int oldest = 0;
    int thickest = 0;
    long pages = 0;

    while (count < MAX && scanf("%30s %d %d", b.title, &b.year, &b.pages) == 3) {
        books[count] = b;
        if (b.year < books[oldest].year) {
            oldest = count;
        }
        if (b.pages > books[thickest].pages) {
            thickest = count;
        }
        pages += b.pages;
        count++;
    }
    if (count == 0) {
        printf("no books\n");
        return 0;
    }
    printf("oldest: %s (%d)\n", books[oldest].title, books[oldest].year);
    printf("thickest: %s (%d)\n", books[thickest].title, books[thickest].pages);
    printf("average: %ld\n", pages / count);
    return 0;
}
