#include <errno.h>
#include <stdio.h>
#include <string.h>
#include "box.h"

#define CUPS_FILL _IOW('c', 1, int)

extern const struct miscdevice *const box_device;       /* from cups.c */

/* What `cat /dev/cups` does. */
static void look(void)
{
    struct file f = box_open(box_device->fops);
    char text[50];
    ssize_t got = 0;

    do {
        got = box_read(&f, text, sizeof text);
        printf("read:      %zd %.*s", got, got > 0 ? (int)got : 1, got > 0 ? text : "\n");
    } while (got > 0);
}

/* What `echo TEXT > /dev/cups` does. */
static void take(const char *text)
{
    struct file f = box_open(box_device->fops);
    ssize_t written = box_write(&f, text, strlen(text));

    printf("take %-5s %s\n", text, written == -1 ? strerror(errno) : "ok");
}

static void wish(const char *what, unsigned int request, void *argument)
{
    struct file f = box_open(box_device->fops);
    int result = box_ioctl(&f, request, argument);

    printf("%-10s %s\n", what, result == -1 ? strerror(errno) : "ok");
}

int main(void)
{
    int more = 3;

    look();
    take("1");
    take("5");
    take("abc");
    take("0");
    wish("fill 3", CUPS_FILL, &more);
    wish("unknown", 12345, &more);
    wish("bad fill", CUPS_FILL, NULL);
    look();
    return 0;
}
