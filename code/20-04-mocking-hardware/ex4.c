#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#define ROWS     2
#define COLUMNS 16

/* The spy: takes the place of the real bus. */
static void bus_send(bool is_command, uint8_t byte)
{
    if (is_command) {
        printf("[%02X]", byte);
    } else {
        printf("%c", byte);
    }
}

static void display_text(int row, int column, const char *text)
{
    if (row < 0 || row >= ROWS || column < 0 || column >= COLUMNS) {
        return;
    }
    bus_send(true, (uint8_t)(0x80 + row * 0x40 + column));
    for (int i = 0; text[i] != '\0' && column + i < COLUMNS; i++) {
        bus_send(false, (uint8_t)text[i]);
    }
}

int main(void)
{
    display_text(0, 0, "Hello");
    printf("\n");
    display_text(1, 10, "21.5 degrees");
    printf("\n");
    display_text(2, 0, "no");
    printf("\n");
    display_text(0, 15, "AB");
    printf("\n");
    return 0;
}
