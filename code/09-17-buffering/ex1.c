#include <stdio.h>

/* How many bytes are in the file, as somebody else sees it? */
static int bytes_in(const char *name)
{
    FILE *file = fopen(name, "r");
    int count = 0;

    if (file == NULL) {
        return -1;
    }
    while (fgetc(file) != EOF) {
        count++;
    }
    fclose(file);
    return count;
}

int main(void)
{
    FILE *out = fopen("ex1.tmp", "w");

    if (out == NULL) {
        return 1;
    }
    setvbuf(out, NULL, _IOLBF, BUFSIZ);
    printf("%d\n", bytes_in("ex1.tmp"));
    fputs("12345\n", out);
    printf("%d\n", bytes_in("ex1.tmp"));
    fflush(out);
    printf("%d\n", bytes_in("ex1.tmp"));
    fputs("67890\n", out);
    printf("%d\n", bytes_in("ex1.tmp"));
    fclose(out);
    printf("%d\n", bytes_in("ex1.tmp"));
    remove("ex1.tmp");
    return 0;
}
