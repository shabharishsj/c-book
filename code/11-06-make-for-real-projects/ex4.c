#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#define MAX_HEADERS 50

static bool is_known(char headers[][100], int count, const char *name)
{
    for (int i = 0; i < count; i++) {
        if (strcmp(headers[i], name) == 0) {
            return true;
        }
    }
    return false;
}

int main(int argc, char *argv[])
{
    static char headers[MAX_HEADERS][100];
    char line[500] = "";
    int count = 0;
    size_t length = argc == 2 ? strlen(argv[1]) : 0;

    if (length < 3 || strcmp(argv[1] + length - 2, ".c") != 0) {
        fprintf(stderr, "Usage: ex4 FILE.c\n");
        return 2;
    }
    while (fgets(line, sizeof line, stdin) != NULL) {
        char name[100] = "";

        if (sscanf(line, " # include \"%99[^\"]\"", name) == 1
            && !is_known(headers, count, name) && count < MAX_HEADERS) {
            strcpy(headers[count], name);
            count++;
        }
    }
    printf("%.*s.o: %s", (int)(length - 2), argv[1], argv[1]);
    for (int i = 0; i < count; i++) {
        printf(" %s", headers[i]);
    }
    printf("\n");
    return 0;
}
