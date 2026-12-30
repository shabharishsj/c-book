#include <stddef.h>
#include <stdio.h>
#include <string.h>

struct message {
    char kind;
    int length;
    short port;
    char flag;
    double time;
};

struct member {
    char letter;
    size_t place;
    size_t size;
};

enum { LARGEST = 64 };

static void draw(const struct member *members, size_t count, size_t size)
{
    char picture[LARGEST];
    size_t unused = 0;

    if (size > LARGEST) {
        printf("too large\n");
        return;
    }
    memset(picture, '.', sizeof picture);
    for (size_t i = 0; i < count; i++) {
        memset(picture + members[i].place, members[i].letter, members[i].size);
    }
    for (size_t i = 0; i < size; i++) {
        if (i > 0 && i % 8 == 0) {
            putchar(' ');
        }
        putchar(picture[i]);
        if (picture[i] == '.') {
            unused++;
        }
    }
    printf("\n%zu bytes, %zu unused\n", size, unused);
}

int main(void)
{
    struct message m = {0};
    const struct member members[] = {
        {'k', offsetof(struct message, kind), sizeof m.kind},
        {'l', offsetof(struct message, length), sizeof m.length},
        {'p', offsetof(struct message, port), sizeof m.port},
        {'f', offsetof(struct message, flag), sizeof m.flag},
        {'t', offsetof(struct message, time), sizeof m.time}
    };

    draw(members, sizeof members / sizeof members[0], sizeof m);
    return 0;
}
