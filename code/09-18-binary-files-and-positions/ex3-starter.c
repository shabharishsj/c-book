#include <stdint.h>
#include <stdio.h>

enum { SEATS = 10 };

static int32_t seat_get(FILE *file, int seat)
{
    int32_t ticket = 0;

    fseek(file, seat, SEEK_SET);
    fread(&ticket, 1, sizeof ticket, file);
    return ticket;
}

static void seat_set(FILE *file, int seat, int32_t ticket)
{
    fseek(file, seat * (long)sizeof ticket, SEEK_CUR);
    fwrite(&ticket, sizeof ticket, 1, file);
}

int main(void)
{
    FILE *file = tmpfile();

    if (file == NULL) {
        return 1;
    }
    for (int i = 0; i < SEATS; i++) {
        seat_set(file, i, 0);
    }
    seat_set(file, 3, 77);
    printf("seat 3: %d\n", (int)seat_get(file, 3));
    printf("seat 4: %s\n", seat_get(file, 4) == 0 ? "free" : "taken");
    printf("%ld seats\n", ftell(file) / (long)sizeof(int32_t));
    fclose(file);
    return 0;
}
