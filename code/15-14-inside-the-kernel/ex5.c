#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "box.h"

enum { PLACES = 8, MOST = 100 };

#define RING_COUNT _IOR('r', 1, int)

/* ---- the driver ---- */

static DEFINE_MUTEX(lock);
static char items[PLACES];
static unsigned int in = 0;
static unsigned int out = 0;

static size_t smaller(size_t a, size_t b)
{
	return a < b ? a : b;
}

static ssize_t ring_read(struct file *file, char __user *buffer, size_t size, loff_t *place)
{
	char text[PLACES];
	ssize_t result;
	size_t n;

	(void)file;
	(void)place;
	mutex_lock(&lock);
	n = smaller(size, in - out);
	for (size_t i = 0; i < n; i++)
		text[i] = items[(out + i) % PLACES];
	if (in == out && size > 0) {
		result = -EAGAIN;
	} else if (copy_to_user(buffer, text, n) != 0) {
		result = -EFAULT;               /* out stays: nothing is lost */
	} else {
		out += (unsigned int)n;
		result = (ssize_t)n;
	}
	mutex_unlock(&lock);
	return result;
}

static ssize_t ring_write(struct file *file, const char __user *data, size_t size,
                          loff_t *place)
{
	char text[PLACES];
	ssize_t result;
	size_t n;

	(void)file;
	(void)place;
	mutex_lock(&lock);
	n = smaller(size, PLACES - (in - out));
	if (n == 0 && size > 0) {
		result = -EAGAIN;
	} else if (copy_from_user(text, data, n) != 0) {
		result = -EFAULT;
	} else {
		for (size_t i = 0; i < n; i++)
			items[(in + i) % PLACES] = text[i];
		in += (unsigned int)n;
		result = (ssize_t)n;
	}
	mutex_unlock(&lock);
	return result;
}

static long ring_ioctl(struct file *file, unsigned int request, unsigned long argument)
{
	int count;

	(void)file;
	if (request != RING_COUNT)
		return -ENOTTY;
	mutex_lock(&lock);
	count = (int)(in - out);
	mutex_unlock(&lock);
	return copy_to_user((int __user *)argument, &count, sizeof(count)) != 0 ? -EFAULT : 0;
}

static const struct file_operations operations = {
	.read = ring_read, .write = ring_write, .unlocked_ioctl = ring_ioctl
};

/* ---- the user ---- */

static bool execute(struct file *f, const char *command)
{
    char text[MOST];

    if (strncmp(command, "w:", 2) == 0) {
        ssize_t n = box_write(f, command + 2, strlen(command + 2));

        if (n >= 0) {
            printf("wrote %zd\n", n);
        }
        return n >= 0;
    }
    if (strncmp(command, "r:", 2) == 0) {
        int wanted = atoi(command + 2);

        if (wanted >= 1 && wanted <= MOST) {
            ssize_t n = box_read(f, text, (size_t)wanted);

            if (n >= 0) {
                printf("read \"%.*s\"\n", (int)n, text);
            }
            return n >= 0;
        }
    }
    if (strcmp(command, "c") == 0) {
        int count = 0;
        bool ok = box_ioctl(f, RING_COUNT, &count) == 0;

        if (ok) {
            printf("waiting %d\n", count);
        }
        return ok;
    }
    errno = EINVAL;
    return false;
}

int main(int argc, char *argv[])
{
    struct file f = box_open(&operations);

    for (int i = 1; i < argc; i++) {
        if (!execute(&f, argv[i])) {
            printf("%s\n", strerror(errno));
        }
    }
    return 0;
}
