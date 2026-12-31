#include <stdio.h>
#include "box.h"

static ssize_t word_read(struct file *file, char __user *buffer, size_t size, loff_t *place)
{
	(void)file;
	return simple_read_from_buffer(buffer, size, place, "kernel\n", 7);
}

static const struct file_operations operations = {.read = word_read};

int main(void)
{
    struct file f = box_open(&operations);
    char text[5] = "";

    printf("%zd\n", box_read(&f, text, 4));
    printf("%.4s\n", text);
    printf("%zd\n", box_read(&f, text, 4));
    printf("%zd\n", box_read(&f, text, 4));
    printf("%zd\n", box_write(&f, "x", 1));
    return 0;
}
