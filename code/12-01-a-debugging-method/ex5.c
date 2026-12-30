#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#define SIZE 200

/* The broken program: it fails if a ( comes somewhere before a ; */
static bool fails(const char *text)
{
    const char *open = strchr(text, '(');

    return open != NULL && strchr(open, ';') != NULL;
}

/* Copies the text without the piece. */
static void leave_out(char *out, const char *text, size_t start, size_t length)
{
    size_t total = strlen(text);
    size_t end = start + length < total ? start + length : total;

    memcpy(out, text, start);
    strcpy(out + start, text + end);
}

/* One pass with pieces of this length. true if something was removed. */
static bool pass(char *text, size_t length)
{
    bool removed = false;
    size_t start = 0;

    while (start < strlen(text)) {
        char shorter[SIZE] = "";

        leave_out(shorter, text, start, length);
        if (fails(shorter)) {
            strcpy(text, shorter);
            removed = true;
        } else {
            start += length;
        }
    }
    return removed;
}

static void shrink(char *text)
{
    size_t length = strlen(text) / 2;

    while (length > 1) {
        pass(text, length);
        length /= 2;
    }
    while (pass(text, 1)) {
        /* again, until no single character can go */
    }
}

int main(void)
{
    char text[SIZE] = "";

    if (fgets(text, sizeof text, stdin) != NULL) {
        text[strcspn(text, "\n")] = '\0';
    }
    if (!fails(text)) {
        printf("no failure\n");
        return 1;
    }
    shrink(text);
    printf("%s\n", text);
    return 0;
}
