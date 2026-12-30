#include <stdbool.h>
#include <stdio.h>

static bool next(FILE *in, int *value)
{
    return fscanf(in, "%d", value) == 1;
}

/* Hands back how many numbers were written, or -1. */
static long merge(FILE *a, FILE *b, FILE *out)
{
    int x = 0;
    int y = 0;
    bool have_x = next(a, &x);
    bool have_y = next(b, &y);
    long count = 0;

    while (have_x || have_y) {
        if (have_x && (!have_y || x <= y)) {
            fprintf(out, "%d\n", x);
            have_x = next(a, &x);
        } else {
            fprintf(out, "%d\n", y);
            have_y = next(b, &y);
        }
        count++;
    }
    /* both must have come to a real end */
    return feof(a) && feof(b) && !ferror(out) ? count : -1;
}

static bool create(const char *name, const char *content)
{
    FILE *file = fopen(name, "w");

    if (file == NULL) {
        return false;
    }
    fputs(content, file);
    return fclose(file) == 0;
}

static long merge_files(const char *first, const char *second, const char *result)
{
    long count = -1;
    FILE *a = fopen(first, "r");
    FILE *b = fopen(second, "r");
    FILE *out = a != NULL && b != NULL ? fopen(result, "w") : NULL;

    if (a == NULL) {
        perror(first);
    } else if (b == NULL) {
        perror(second);
    } else if (out == NULL) {
        perror(result);
    } else {
        count = merge(a, b, out);
        if (count < 0) {
            fprintf(stderr, "wrong content, or reading or writing failed\n");
        }
    }
    if (a != NULL) {
        fclose(a);
    }
    if (b != NULL) {
        fclose(b);
    }
    if (out != NULL && fclose(out) != 0) {
        perror(result);
        count = -1;
    }
    return count;
}

int main(int argc, char *argv[])
{
    const char *names[] = {"a.tmp", "b.tmp", "ab.tmp"};

    if (argc == 4) {
        for (int i = 0; i < 3; i++) {
            names[i] = argv[i + 1];
        }
    } else if (argc != 1) {
        fprintf(stderr, "Usage: ex5 [first second result]\n");
        return 1;
    } else if (!create(names[0], "1\n4\n4\n9\n") || !create(names[1], "2\n4\n10\n")) {
        perror("creating the examples");
        return 1;
    }

    long count = merge_files(names[0], names[1], names[2]);

    if (count < 0) {
        return 1;
    }
    if (argc == 1) {
        FILE *file = fopen(names[2], "r");
        int value = 0;

        for (long i = 0; file != NULL && next(file, &value); i++) {
            printf("%d%s", value, i + 1 < count ? " " : "\n");
        }
        if (file != NULL) {
            fclose(file);
        }
        for (int i = 0; i < 3; i++) {
            remove(names[i]);
        }
    }
    printf("%ld numbers\n", count);
    return 0;
}
