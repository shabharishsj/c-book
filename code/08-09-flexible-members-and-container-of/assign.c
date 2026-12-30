#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct message {
    size_t length;
    char text[];
};

int main(void)
{
    struct message *a = calloc(1, sizeof *a + 6);
    struct message *b = calloc(1, sizeof *b + 6);

    if (a != NULL && b != NULL) {
        a->length = 5;
        strcpy(a->text, "Hello");
        *b = *a;
        printf("%zu \"%s\"\n", b->length, b->text);
    }
    free(a);
    free(b);
    return 0;
}
