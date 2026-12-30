#include <stdint.h>
#include <stdio.h>

struct reading {
    int32_t minute;
    int32_t tenths;
};

int main(void)
{
    const struct reading out[] = {{0, 201}, {10, 205}, {20, 198}};
    struct reading in[3] = {{0, 0}};
    FILE *file = fopen("readings.tmp", "wb");

    if (file == NULL) {
        perror("readings.tmp");
        return 1;
    }

    size_t written = fwrite(out, sizeof out[0], 3, file);

    if (fclose(file) != 0 || written != 3) {
        perror("readings.tmp");
        return 1;
    }

    file = fopen("readings.tmp", "rb");
    if (file == NULL) {
        perror("readings.tmp");
        return 1;
    }

    size_t count = fread(in, sizeof in[0], 3, file);

    fclose(file);
    for (size_t i = 0; i < count; i++) {
        printf("%d: %d\n", (int)in[i].minute, (int)in[i].tenths);
    }
    remove("readings.tmp");
    return 0;
}
