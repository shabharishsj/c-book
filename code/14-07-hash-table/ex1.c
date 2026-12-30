#include <stdio.h>

static unsigned int hash_text(const char *text)
{
    unsigned int hash = 0;

    for (; *text != '\0'; text++) {
        hash = hash * 31 + (unsigned int)(*text - 'a') + 1;
    }
    return hash;
}

int main(void)
{
    printf("%u ", hash_text("abc") % 8);
    printf("%u ", hash_text("cab") % 8);
    printf("%u\n", hash_text("bad") % 8);
    return 0;
}
