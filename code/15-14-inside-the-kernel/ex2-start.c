#include <stdint.h>
#include <stdio.h>
#include "box.h"

static DEFINE_MUTEX(lock);
static int last = 0;

static ssize_t counter_read(struct file *file, char __user *buffer, size_t size,
                            loff_t *place)
{
	/* TODO */
	(void)file;
	(void)buffer;
	(void)size;
	(void)place;
	(void)last;
	(void)lock;
	return 0;
}

static const struct file_operations operations = {.read = counter_read};

/* What cat does, but only 1 byte at a time. */
static void cat(void)
{
    struct file f = box_open(&operations);
    char c = 0;

    while (box_read(&f, &c, 1) == 1) {
        putchar(c);
    }
}

int main(void)
{
    cat();
    cat();
    cat();
    return 0;
}
