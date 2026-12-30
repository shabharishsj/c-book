#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

struct one {
    unsigned int a : 20;
    unsigned int b : 10;
};

struct two {
    unsigned int a : 20;
    unsigned int b : 20;
};

struct bytes {
    uint8_t a : 5;
    uint8_t b : 5;
};

struct closed {
    unsigned int a : 3;
    unsigned int : 0;
    unsigned int b : 3;
};

struct mixed {
    bool active : 1;
    bool visible : 1;
    uint8_t level : 6;
    uint8_t name_length;
};

int main(void)
{
    printf("%zu %zu %zu %zu %zu\n", sizeof(struct one), sizeof(struct two),
           sizeof(struct bytes), sizeof(struct closed), sizeof(struct mixed));
    return 0;
}
