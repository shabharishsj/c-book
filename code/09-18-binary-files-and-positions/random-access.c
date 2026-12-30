#include <stdint.h>
#include <stdio.h>

/* The records are int32_t, one behind the other. 0: ok, -1: error. */
static int read_at(FILE *file, long index, int32_t *value)
{
    if (fseek(file, index * (long)sizeof *value, SEEK_SET) != 0) {
        return -1;
    }
    return fread(value, sizeof *value, 1, file) == 1 ? 0 : -1;
}

static int write_at(FILE *file, long index, int32_t value)
{
    if (fseek(file, index * (long)sizeof value, SEEK_SET) != 0) {
        return -1;
    }
    return fwrite(&value, sizeof value, 1, file) == 1 ? 0 : -1;
}

int main(void)
{
    FILE *file = fopen("squares.tmp", "w+b");
    int32_t value = 0;

    if (file == NULL) {
        perror("squares.tmp");
        return 1;
    }
    for (int32_t i = 0; i < 1000; i++) {
        write_at(file, i, i * i);
    }
    if (read_at(file, 30, &value) == 0) {
        printf("number 30: %d\n", (int)value);
    }
    write_at(file, 30, -1);                     /* change only this one */
    read_at(file, 30, &value);
    printf("number 30: %d\n", (int)value);

    if (fseek(file, 0, SEEK_END) == 0) {
        printf("%ld records\n", ftell(file) / (long)sizeof value);
    }
    fclose(file);
    remove("squares.tmp");
    return 0;
}
