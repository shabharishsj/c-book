#include <stdio.h>

static void put(const char *mode, const char *text)
{
    FILE *file = fopen("ex1.tmp", mode);

    if (file != NULL) {
        fputs(text, file);
        fclose(file);
    }
}

int main(void)
{
    put("w", "one ");
    put("a", "two ");
    put("w", "three ");
    put("a", "four ");
    put("r", "five ");

    FILE *file = fopen("ex1.tmp", "r");
    char line[80] = "";

    if (file != NULL && fgets(line, sizeof line, file) != NULL) {
        printf("%s\n", line);
    }
    if (file != NULL) {
        fclose(file);
    }
    remove("ex1.tmp");
    return 0;
}
