/* BROKEN - do not copy */
#include <stdio.h>
#include <string.h>

struct device {
    char message[16];
    char password[16];
};

/* The message says itself how long it is: "4:ping" */
static void answer(struct device *d, const char *request)
{
    int length = 0;
    const char *text = strchr(request, ':');

    if (text == NULL || sscanf(request, "%2d", &length) != 1) {
        return;
    }
    snprintf(d->message, sizeof d->message, "%s", text + 1);
    for (int i = 0; i < length; i++) {
        const char *bytes = (const char *)d;

        putchar(bytes[i] == '\0' ? '.' : bytes[i]);
    }
    putchar('\n');
}

int main(void)
{
    struct device d = {.password = "tulip"};

    answer(&d, "4:ping");
    answer(&d, "32:ping");
    return 0;
}
