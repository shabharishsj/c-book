#include <stdio.h>

static int add_line(const char *name, const char *text)
{
    FILE *file = fopen(name, "a");

    if (file == NULL) {
        return -1;
    }
    fprintf(file, "%s\n", text);
    return fclose(file);
}

int main(void)
{
    remove("diary.txt");        /* delete an old one */
    if (add_line("diary.txt", "Monday: rain") != 0
        || add_line("diary.txt", "Tuesday: sun") != 0) {
        perror("diary.txt");
        return 1;
    }

    FILE *file = fopen("diary.txt", "r");
    char line[80] = "";

    if (file == NULL) {
        perror("diary.txt");
        return 1;
    }
    while (fgets(line, sizeof line, file) != NULL) {
        fputs(line, stdout);
    }
    fclose(file);
    remove("diary.txt");
    return 0;
}
