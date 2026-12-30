#include <stdio.h>

int main(void)
{
    FILE *file = tmpfile();
    char line[32] = "";

    if (file == NULL) {
        perror("tmpfile");
        return 1;
    }
    fputs("only for a moment\n", file);
    rewind(file);
    if (fgets(line, sizeof line, file) != NULL) {
        printf("%s", line);
    }
    fclose(file);               /* and it is gone */
    return 0;
}
