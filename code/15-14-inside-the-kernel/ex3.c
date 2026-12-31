#include <stdio.h>
#include "box.h"

static int value = 0;

static ssize_t number_write(struct file *file, const char __user *data, size_t size,
                            loff_t *place)
{
	int result = kstrtoint_from_user(data, size, 10, &value);

	(void)file;
	(void)place;
	return result != 0 ? result : (ssize_t)size;
}

static const struct file_operations operations = {.write = number_write};

/* Like every good program: go on until everything is written. */
static void write_all(struct file *f, const char *data, size_t size)
{
    size_t done = 0;

    for (int attempt = 1; attempt <= 5; attempt++) {
        ssize_t written = box_write(f, data + done, size - done);

        if (written == -1) {
            perror("write");
            return;
        }
        done += (size_t)written;
        if (done == size) {
            printf("written after %d attempts\n", attempt);
            return;
        }
    }
    printf("given up\n");
}

int main(void)
{
    struct file f = box_open(&operations);

    write_all(&f, "7\n", 2);
    printf("value %d\n", value);
    return 0;
}
