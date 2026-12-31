#include <stdio.h>

enum { PLACES = 4, LENGTH = 16 };

static char ring[PLACES][LENGTH];
static int count;

static void send(const char *text)
{
    snprintf(ring[count], LENGTH, "%s", text);
    count++;
}

int main(void)
{
    char buffer[LENGTH];

    snprintf(buffer, sizeof buffer, "door open");
    send(buffer);
    snprintf(buffer, sizeof buffer, "%d degrees", 21);
    send(buffer);
    snprintf(buffer, sizeof buffer, "alarm off");
    send(buffer);
    for (int i = 0; i < count; i++) {
        printf("%s\n", ring[i]);
    }
    return 0;
}
