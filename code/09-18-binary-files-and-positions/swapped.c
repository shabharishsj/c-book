#include <stdio.h>

int main(void)
{
    char data[100] = "";
    FILE *file = tmpfile();

    if (file == NULL) {
        return 1;
    }
    fputs("only 26 bytes are in here\n", file);
    rewind(file);

    size_t got = fread(data, 100, 1, file);

    printf("%zu\n", got);
    fclose(file);
    return 0;
}
