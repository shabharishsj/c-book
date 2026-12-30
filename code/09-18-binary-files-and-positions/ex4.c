#include <stdio.h>
#include <stdlib.h>

/* Where do the last n lines begin? -1: error. */
static long find_start(FILE *file, long n)
{
    long found = 0;

    if (fseek(file, 0, SEEK_END) != 0) {
        return -1;
    }

    long end = ftell(file);

    /* the byte at end - 1 may be the newline of the last line: skip it */
    for (long position = end - 2; position >= 0; position--) {
        if (fseek(file, position, SEEK_SET) != 0) {
            return -1;
        }
        if (fgetc(file) == '\n') {
            found++;
            if (found == n) {
                return position + 1;
            }
        }
    }
    return end < 0 ? -1 : 0;
}

int main(int argc, char *argv[])
{
    long n = argc == 2 ? strtol(argv[1], NULL, 10) : 0;

    if (n < 1 || n > 1000) {
        fprintf(stderr, "Usage: ex4 lines (1 to 1000)\n");
        return 1;
    }

    FILE *file = tmpfile();

    if (file == NULL) {
        perror("tmpfile");
        return 1;
    }
    for (int c = getchar(); c != EOF; c = getchar()) {
        fputc(c, file);
    }

    long start = find_start(file, n);

    if (ferror(file) || start < 0 || fseek(file, start, SEEK_SET) != 0) {
        perror("temporary file");
        fclose(file);
        return 1;
    }
    for (int c = fgetc(file); c != EOF; c = fgetc(file)) {
        putchar(c);
    }
    fclose(file);
    return 0;
}
