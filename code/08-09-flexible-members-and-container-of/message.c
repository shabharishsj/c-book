#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct message {
    size_t length;
    char text[];
};

int main(void)
{
    const char *words = "Come home, dinner is ready.";
    size_t length = strlen(words);
    struct message *m = malloc(sizeof *m + length + 1);

    if (m == NULL) {
        return 1;
    }
    m->length = length;
    memcpy(m->text, words, length + 1);
    printf("%zu: %s\n", m->length, m->text);
    printf("sizeof: %zu\n", sizeof *m);
    free(m);
    return 0;
}
