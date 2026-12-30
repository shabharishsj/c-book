#include <stdio.h>

/* Without an argument, it reads from the keyboard. */
int main(int argc, char *argv[])
{
    const char *name = argc > 1 ? argv[1] : "stdin";
    FILE *file = argc > 1 ? fopen(name, "r") : stdin;
    int number = 0;
    long sum = 0;

    if (file == NULL) {
        perror(name);
        return 1;
    }
    while (fscanf(file, "%d", &number) == 1) {
        sum += number;
    }
    if (ferror(file)) {
        perror(name);
        fclose(file);
        return 1;
    }
    if (!feof(file)) {
        fprintf(stderr, "%s: not a number\n", name);
        fclose(file);
        return 1;
    }
    fclose(file);
    printf("sum %ld\n", sum);
    return 0;
}
