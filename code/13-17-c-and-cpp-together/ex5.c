#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { LINE = 101, RESULT = 1000 };

static const char *type_name(char letter)
{
    switch (letter) {
    case 'i': return "int";
    case 'c': return "char";
    case 'd': return "double";
    case 'b': return "bool";
    default:  return NULL;
    }
}

/* Writes the readable form. false if the name was not understood.
   A line has at most 99 characters, and each of them makes at most
   8 characters of the result ("double, "). So it always fits. */
static bool translate(const char *name, char *result)
{
    if (strncmp(name, "_Z", 2) != 0 || !isdigit((unsigned char)name[2])) {
        return false;
    }

    char *types = NULL;
    long length = strtol(name + 2, &types, 10);

    if (length < 1 || (size_t)length >= strlen(types)) {
        return false;
    }

    char *end = result + sprintf(result, "%.*s(", (int)length, types);
    bool first = true;

    types += length;
    if (strcmp(types, "v") == 0) {
        types++;
    }
    while (*types != '\0') {
        int stars = 0;

        while (*types == 'P') {
            stars++;
            types++;
        }

        const char *type = type_name(*types);

        if (type == NULL) {
            return false;
        }
        end += sprintf(end, "%s%s", first ? "" : ", ", type);
        for (int i = 0; i < stars; i++) {
            *end++ = '*';
        }
        first = false;
        types++;
    }
    strcpy(end, ")");
    return true;
}

int main(void)
{
    char line[LINE] = "";
    char result[RESULT] = "";

    while (fgets(line, sizeof line, stdin) != NULL) {
        line[strcspn(line, "\n")] = '\0';
        printf("%s\n", translate(line, result) ? result : line);
    }
    return 0;
}
