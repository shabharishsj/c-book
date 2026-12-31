#include <errno.h>
#include <stdio.h>
#include <string.h>
#include "box.h"

enum { MEMO = 15 };

/* ---- the driver ---- */

static DEFINE_MUTEX(lock);
static char memo[MEMO + 1] = "";

static ssize_t memo_read(struct file *file, char __user *buffer, size_t size, loff_t *place)
{
	char text[MEMO + 2];
	int length;

	(void)file;
	mutex_lock(&lock);
	length = scnprintf(text, sizeof(text), "%s\n", memo);
	mutex_unlock(&lock);
	return simple_read_from_buffer(buffer, size, place, text, length);
}

static ssize_t memo_write(struct file *file, const char __user *data, size_t size,
                          loff_t *place)
{
	char text[MEMO + 2];            /* text, '\n' and 0 */
	size_t length = size;

	(void)file;
	(void)place;
	if (size > MEMO + 1)
		return -EMSGSIZE;       /* before anything is copied */
	if (copy_from_user(text, data, size) != 0)
		return -EFAULT;
	if (length > 0 && text[length - 1] == '\n')
		length--;
	if (length > MEMO)
		return -EMSGSIZE;
	text[length] = '\0';

	mutex_lock(&lock);
	memcpy(memo, text, length + 1);
	mutex_unlock(&lock);
	return (ssize_t)size;
}

static const struct file_operations operations = {.read = memo_read, .write = memo_write};

/* ---- the user ---- */

static bool print_all(struct file *f)
{
    char piece[4];
    ssize_t got = 0;

    while ((got = box_read(f, piece, sizeof piece)) > 0) {
        printf("%.*s", (int)got, piece);
    }
    return got == 0;
}

int main(int argc, char *argv[])
{
    for (int i = 1; i < argc; i++) {
        struct file f = box_open(&operations);
        bool ok = false;

        if (strcmp(argv[i], "read") == 0) {
            ok = print_all(&f);
        } else if (strcmp(argv[i], "bad") == 0) {
            ok = box_write(&f, NULL, 3) == 3;
        } else {
            char line[1000];
            int size = snprintf(line, sizeof line, "%.900s\n", argv[i]);

            ok = box_write(&f, line, (size_t)size) == size;
        }
        if (!ok) {
            printf("%s\n", strerror(errno));
        }
    }
    return 0;
}
