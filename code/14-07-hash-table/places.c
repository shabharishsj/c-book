#include <stdint.h>
#include <stdio.h>

/* The FNV-1a hash of a text. */
static uint32_t hash_text(const char *text)
{
    uint32_t hash = 2166136261U;

    for (; *text != '\0'; text++) {
        hash ^= (unsigned char)*text;
        hash *= 16777619U;
    }
    return hash;
}

int main(void)
{
    const char *const words[] = {"apple", "pear", "plum", "peach", "apples"};

    for (int i = 0; i < 5; i++) {
        uint32_t hash = hash_text(words[i]);

        printf("%-7s %10u  place %u of 8\n", words[i], (unsigned int)hash,
               (unsigned int)(hash % 8));
    }
    return 0;
}
