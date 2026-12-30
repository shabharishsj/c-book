#include <stdio.h>
#include <string.h>

struct builder {
    char *next;         /* here the next text begins */
    char *end;          /* address behind the array */
    bool cut;           /* was something cut off? */
};

/* Adds a text. If there is not enough room, it takes as much as fits. */
static void append(struct builder *b, const char *text)
{
    if (b->cut) {
        return;
    }

    char *behind = memccpy(b->next, text, '\0', (size_t)(b->end - b->next));

    if (behind == nullptr) {
        b->next = b->end - 1;
        *b->next = '\0';
        b->cut = true;
    } else {
        b->next = behind - 1;
    }
}

int main(int argc, char **argv)
{
    char text[16] = {};
    struct builder b = {.next = text, .end = text + sizeof text};

    for (int i = 1; i < argc; i++) {
        append(&b, argv[i]);
    }
    printf("[%s]\n", text);
    if (b.cut) {
        printf("cut\n");
    }
    return 0;
}
