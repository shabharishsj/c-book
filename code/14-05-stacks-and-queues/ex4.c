#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { DEPTH = 20 };

/* Calculates one word. Returns a message, or NULL if all is well. */
static const char *step(double *stack, int *count, const char *word)
{
    char *end = NULL;
    double number = strtod(word, &end);

    if (end != word && *end == '\0') {
        if (*count == DEPTH) {
            return "too deep";
        }
        stack[(*count)++] = number;
        return NULL;
    }
    if (strlen(word) != 1 || strchr("+-*/", word[0]) == NULL) {
        return "unknown";
    }
    if (*count < 2) {
        return "number missing";
    }

    double right = stack[--*count];
    double *left = &stack[*count - 1];

    switch (word[0]) {
    case '+': *left += right; break;
    case '-': *left -= right; break;
    case '*': *left *= right; break;
    default:
        if (right == 0.0) {
            return "division by zero";
        }
        *left /= right;
    }
    return NULL;
}

int main(void)
{
    char line[200] = "";

    while (fgets(line, sizeof line, stdin) != NULL) {
        double stack[DEPTH];
        int count = 0;
        const char *message = NULL;
        const char *word = strtok(line, " \n");

        if (word == NULL) {
            continue;
        }
        while (word != NULL && message == NULL) {
            message = step(stack, &count, word);
            if (message == NULL) {
                word = strtok(NULL, " \n");
            }
        }
        if (message != NULL && strcmp(message, "unknown") == 0) {
            printf("unknown: %s\n", word);
        } else if (message != NULL) {
            printf("%s\n", message);
        } else if (count > 1) {
            printf("too many numbers\n");
        } else {
            printf("%g\n", stack[0]);
        }
    }
    return 0;
}
