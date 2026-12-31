#ifndef BOX_H
#define BOX_H

/* A stand-in for the kernel, only for trying things out. The functions have
   the names and rules of the real ones, but run in a normal program. */
#include <errno.h>
#include <pthread.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/types.h>

#define __user                          /* only a mark for the reader */
#define THIS_MODULE NULL
#define MISC_DYNAMIC_MINOR 255
#define MODULE_LICENSE(text) _Static_assert(1, text)
#define MODULE_DESCRIPTION(text) _Static_assert(1, text)

struct mutex { pthread_mutex_t m; };

#define DEFINE_MUTEX(name) struct mutex name = {PTHREAD_MUTEX_INITIALIZER}

static inline void mutex_lock(struct mutex *m) { pthread_mutex_lock(&m->m); }
static inline void mutex_unlock(struct mutex *m) { pthread_mutex_unlock(&m->m); }

struct file {
    const struct file_operations *operations;
    loff_t place;
    void *private_data;                 /* for the driver */
};

struct file_operations {
    void *owner;
    ssize_t (*read)(struct file *, char __user *, size_t, loff_t *);
    ssize_t (*write)(struct file *, const char __user *, size_t, loff_t *);
    long (*unlocked_ioctl)(struct file *, unsigned int, unsigned long);
};

struct miscdevice {
    int minor;
    const char *name;
    const struct file_operations *fops;
    mode_t mode;
};

/* In place of registering: the test program finds the device by this name. */
#define module_misc_device(device) \
    extern const struct miscdevice *const box_device; \
    const struct miscdevice *const box_device = &(device)

/* The real one asks the processor. Here, small addresses count as wrong. */
static inline bool box_address_ok(const void *address)
{
    return (uintptr_t)address >= 4096;
}

/* Both return how many bytes could not be copied. */
static inline unsigned long copy_from_user(void *to, const void __user *from, unsigned long n)
{
    if (n > 0 && !box_address_ok(from)) {
        return n;
    }
    memcpy(to, from, n);
    return 0;
}

static inline unsigned long copy_to_user(void __user *to, const void *from, unsigned long n)
{
    if (n > 0 && !box_address_ok(to)) {
        return n;
    }
    memcpy(to, from, n);
    return 0;
}

/* Like snprintf, but returns how much was really written. */
__attribute__((format(printf, 3, 4)))
static inline int scnprintf(char *text, size_t size, const char *format, ...)
{
    va_list args;

    va_start(args, format);
    int length = vsnprintf(text, size, format, args);
    va_end(args);
    return length < (int)size ? length : (int)size - 1;
}

/* Copies the piece of `from` that begins at *place, and moves *place on. */
static inline ssize_t simple_read_from_buffer(void __user *to, size_t size, loff_t *place,
                                              const void *from, size_t available)
{
    if (*place < 0) {
        return -EINVAL;
    }
    if ((size_t)*place >= available || size == 0) {
        return 0;
    }
    if (size > available - (size_t)*place) {
        size = available - (size_t)*place;
    }

    size_t left = copy_to_user(to, (const char *)from + *place, size);

    if (left == size) {
        return -EFAULT;
    }
    *place += (loff_t)(size - left);
    return (ssize_t)(size - left);
}

/* A whole number as text, perhaps with a line end. 0 or a negative error. */
static inline int kstrtoint_from_user(const char __user *from, size_t size,
                                      unsigned int base, int *result)
{
    char text[40] = "";
    char *end = NULL;

    if (copy_from_user(text, from, size < sizeof text - 1 ? size : sizeof text - 1) != 0) {
        return -EFAULT;
    }
    errno = 0;

    long n = strtol(text, &end, (int)base);

    if (end == text || text[0] == ' ' || (*end != '\0' && strcmp(end, "\n") != 0)) {
        return -EINVAL;
    }
    if (errno == ERANGE || n != (int)n) {
        return -ERANGE;
    }
    *result = (int)n;
    return 0;
}

/* ---- the other side: what a program sees ---- */

static inline struct file box_open(const struct file_operations *operations)
{
    return (struct file){.operations = operations};
}

/* As in the C library: a negative number becomes -1 and errno. */
static inline ssize_t box_result(ssize_t result)
{
    if (result < 0) {
        errno = (int)-result;
        return -1;
    }
    return result;
}

static inline ssize_t box_read(struct file *f, void *buffer, size_t size)
{
    return box_result(f->operations->read == NULL ? -EINVAL
                      : f->operations->read(f, buffer, size, &f->place));
}

static inline ssize_t box_write(struct file *f, const void *data, size_t size)
{
    return box_result(f->operations->write == NULL ? -EINVAL
                      : f->operations->write(f, data, size, &f->place));
}

static inline int box_ioctl(struct file *f, unsigned int request, void *argument)
{
    return (int)box_result(f->operations->unlocked_ioctl == NULL ? -ENOTTY
                           : f->operations->unlocked_ioctl(f, request,
                                                           (unsigned long)argument));
}

#endif
