#include <stdbool.h>
#include <stdio.h>

/* Prints the next word at *position, and moves *position behind it.
   Hands back false if there is none left. */
bool print_next_word(const char **position)
{
    const char *p = *position;

    while (*p == ' ') {
        p++;
    }
    if (*p == '\0') {
        return false;
    }
    printf("[");
    while (*p != ' ' && *p != '\0') {
        printf("%c", *p);
        p++;
    }
    printf("]\n");
    *position = p;
    return true;
}

int main(void)
{
    const char *line = "  pointers to  pointers";
    const char *position = line;

    while (print_next_word(&position)) {
        /* nothing more to do here */
    }
    return 0;
}
