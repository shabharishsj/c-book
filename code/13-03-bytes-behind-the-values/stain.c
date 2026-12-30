#include <stdio.h>
#include <string.h>

struct seat {
    char row;
    int number;
};

static void dump(const void *start, size_t size)
{
    const unsigned char *bytes = start;

    for (size_t i = 0; i < size; i++) {
        printf(" %02x", (unsigned int)bytes[i]);
    }
    printf("\n");
}

int main(void)
{
    struct seat a;
    struct seat b;

    memset(&a, 0xAA, sizeof a);         /* what happened to be there before */
    memset(&b, 0x55, sizeof b);
    a.row = b.row = 'C';
    a.number = b.number = 5;
    dump(&a, sizeof a);
    dump(&b, sizeof b);
    printf("members equal: %d\n", a.row == b.row && a.number == b.number);
    printf("bytes equal:   %d\n", memcmp(&a, &b, sizeof a) == 0);
    return 0;
}
