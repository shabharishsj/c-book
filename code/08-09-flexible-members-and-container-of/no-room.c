#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct message {
    int length;
    char text[];
};

int main(void)
{
    struct message *m = malloc(sizeof *m);

    if (m == NULL) {
        return 1;
    }
    m->length = 5;
    strcpy(m->text, "Hello");
    printf("%s\n", m->text);
    free(m);
    return 0;
}
