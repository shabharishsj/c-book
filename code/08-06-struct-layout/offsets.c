#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

struct record {
    char kind;
    int id;
    char name[6];
    short points;
    double value;
};

int main(void)
{
    printf("kind   at %2zu, size %zu\n", offsetof(struct record, kind), sizeof(char));
    printf("id     at %2zu, size %zu\n", offsetof(struct record, id), sizeof(int));
    printf("name   at %2zu, size %zu\n", offsetof(struct record, name), sizeof(char[6]));
    printf("points at %2zu, size %zu\n", offsetof(struct record, points), sizeof(short));
    printf("value  at %2zu, size %zu\n", offsetof(struct record, value), sizeof(double));
    printf("all       %zu\n", sizeof(struct record));
    return 0;
}
