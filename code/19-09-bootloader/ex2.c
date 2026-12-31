#include <stdint.h>
#include <stdio.h>

enum { MOST = 16 };

#define MAGIC 0x31474D49u

struct image {
    uint32_t magic;
    uint32_t size;
    uint32_t sum;
    uint8_t program[MOST];
};

static const char *image_check(const struct image *image)
{
    uint32_t sum = 0;

    if (image->magic != MAGIC) {
        return "no program";
    }
    if (image->size < 8 || image->size > MOST) {
        return "impossible size";
    }
    for (uint32_t i = 0; i < image->size; i++) {
        sum += image->program[i];
    }
    return sum == image->sum ? "good" : "damaged";
}

int main(void)
{
    const struct image images[] = {
        {.magic = MAGIC, .size = 8, .sum = 36, .program = {1, 2, 3, 4, 5, 6, 7, 8}},
        {.magic = 0xFFFFFFFF, .size = 0xFFFFFFFF, .sum = 0xFFFFFFFF},
        {.magic = MAGIC, .size = 4000000000, .sum = 36},
        {.magic = MAGIC, .size = 8, .sum = 36, .program = {1, 2, 3, 4, 5, 6, 7, 9}},
        {.magic = MAGIC, .size = 4, .sum = 10, .program = {1, 2, 3, 4}}
    };

    for (int i = 0; i < 5; i++) {
        printf("%s\n", image_check(&images[i]));
    }
    return 0;
}
