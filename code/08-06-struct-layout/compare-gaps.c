#include <stdio.h>
#include <string.h>

struct pair {
    char letter;
    int number;
};

int main(void)
{
    struct pair a;
    struct pair b;

    memset(&a, 0xff, sizeof a);
    memset(&b, 0x00, sizeof b);
    a.letter = 'x';
    a.number = 5;
    b.letter = 'x';
    b.number = 5;
    printf("%s\n", memcmp(&a, &b, sizeof a) == 0 ? "equal" : "different");
    return 0;
}
