#include <stdio.h>

int main(void)
{
    FILE *file = tmpfile();

    if (file == NULL) {
        return 1;
    }
    fputs("ABCDEFGHIJ", file);
    fseek(file, 2, SEEK_SET);
    printf("%c", fgetc(file));
    printf("%c", fgetc(file));
    fseek(file, 2, SEEK_CUR);
    printf("%c", fgetc(file));
    fseek(file, -1, SEEK_END);
    printf("%c", fgetc(file));
    printf(" %ld\n", ftell(file));
    fclose(file);
    return 0;
}
