#include <stdint.h>
#include <stdio.h>

static void dump(const char *label, const void *start, size_t size)
{
    const unsigned char *bytes = start;

    printf("%-8s", label);
    for (size_t i = 0; i < size; i++) {
        printf(" %02x", (unsigned int)bytes[i]);
    }
    printf("\n");
}

int main(void)
{
    int32_t year = 2027;
    int32_t minus = -1;
    double half = 0.5;
    char word[] = "Ada";

    dump("2027", &year, sizeof year);
    dump("-1", &minus, sizeof minus);
    dump("0.5", &half, sizeof half);
    dump("Ada", word, sizeof word);
    return 0;
}
