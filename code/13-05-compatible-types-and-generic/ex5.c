#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum { LINE = 200, MAX_WORDS = 30 };

/* Cuts the line into words, in place. Returns how many there are. */
static int split(char *line, const char *words[MAX_WORDS])
{
    int count = 0;

    for (char *w = strtok(line, " \n"); w != NULL && count < MAX_WORDS;
         w = strtok(NULL, " \n")) {
        words[count] = strcmp(w, "signed") == 0 ? "int" : w;
        count++;
    }
    return count;
}

/* The word for the composite type, or NULL if the two do not fit. */
static const char *join(const char *a, const char *b, bool is_size)
{
    if (strcmp(a, b) == 0) {
        return a;
    }
    if (is_size && strcmp(a, "?") == 0) {
        return b;
    }
    if (is_size && strcmp(b, "?") == 0) {
        return a;
    }
    return NULL;
}

int main(void)
{
    char line1[LINE] = "";
    char line2[LINE] = "";
    const char *a[MAX_WORDS] = {NULL};
    const char *b[MAX_WORDS] = {NULL};

    if (fgets(line1, sizeof line1, stdin) == NULL
        || fgets(line2, sizeof line2, stdin) == NULL) {
        return 1;
    }

    int count = split(line1, a);
    bool compatible = split(line2, b) == count;

    for (int i = 0; compatible && i < count; i++) {
        bool is_size = i > 0 && strcmp(a[i - 1], "array") == 0;

        a[i] = join(a[i], b[i], is_size);
        compatible = a[i] != NULL;
    }
    if (!compatible) {
        printf("not compatible\n");
        return 0;
    }
    printf("compatible:");
    for (int i = 0; i < count; i++) {
        printf(" %s", a[i]);
    }
    printf("\n");
    return 0;
}
