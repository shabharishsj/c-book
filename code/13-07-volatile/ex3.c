#include <stdio.h>

enum { DATA = 4, SIZE = 20 };

static const char arriving[] = "volatile";
static int position = 0;
static int reads = 0;

/* Plays the hardware: each read of DATA delivers the next letter. */
static char bus_read(int address)
{
    if (address != DATA) {
        return 0;
    }
    reads++;
    return arriving[position] == '\0' ? '\0' : arriving[position++];
}

static void receive(char *out)
{
    int count = 0;

    while (count < SIZE - 1) {
        char c = bus_read(DATA);

        if (c == '\0') {
            break;
        }
        out[count] = c;
        count++;
    }
    out[count] = '\0';
}

int main(void)
{
    char text[SIZE] = "";

    receive(text);
    printf("%s\n", text);
    printf("%d reads\n", reads);
    return 0;
}
