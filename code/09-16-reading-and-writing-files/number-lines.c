#include <stdio.h>
#include <string.h>

/* Copies in to out, with a number in front of each line. 0: ok, -1: error. */
static int number_lines(FILE *in, FILE *out)
{
    char line[256] = "";
    int number = 0;
    int at_start = 1;           /* a very long line comes in several pieces */

    while (fgets(line, sizeof line, in) != NULL) {
        if (at_start) {
            number++;
            fprintf(out, "%3d  ", number);
        }
        fputs(line, out);
        at_start = strchr(line, '\n') != NULL;
    }
    return ferror(in) || ferror(out) ? -1 : 0;
}

static int create_example(const char *name)
{
    FILE *file = fopen(name, "w");

    if (file == NULL) {
        return -1;
    }
    fputs("Roses are red,\nviolets are blue,\n\nthis is line four.\n", file);
    return fclose(file);
}

int main(int argc, char *argv[])
{
    if (argc != 3) {
        fprintf(stderr, "Usage: number-lines from to\n");
        return 1;
    }
    if (create_example(argv[1]) != 0) {
        perror(argv[1]);
        return 1;
    }

    FILE *in = fopen(argv[1], "r");

    if (in == NULL) {
        perror(argv[1]);
        return 1;
    }

    FILE *out = fopen(argv[2], "w");

    if (out == NULL) {
        perror(argv[2]);
        fclose(in);
        return 1;
    }

    int result = number_lines(in, out);

    fclose(in);
    if (fclose(out) != 0 || result != 0) {
        perror(argv[2]);
        return 1;
    }
    printf("done\n");
    return 0;
}
