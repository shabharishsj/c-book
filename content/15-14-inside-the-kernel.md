# Inside the kernel

In [TCP sockets](15-09-tcp-sockets.md), you wrote a server that manages a coffee pot. Whoever wanted to know how much was left needed a special client, with an address, a port and a protocol.

There is a much simpler way to ask. What if the pot were a *file*?

```
cat /dev/cups               how much is left?
echo 1 > /dev/cups          take a cup
```

No client, no protocol. Every program that can read a file could ask: `cat`, a shell script, Python, your own programs with `open` and `read`. On the disk, there would be no such file. Behind the name, there would be a *function*, and it would be called each time somebody reads.

That is exactly what `/dev/null` is, and `/dev/ttyUSB0`, and every camera and every keyboard. Until now, you have stood in front of the counter of the kernel and asked for things. In this chapter, you go to the other side of it, and write what answers a `read`: a driver.

::: goals
- Say what is different when programming in the kernel
- Read a small driver, and explain each of its functions
- Check data from user programs as strictly as the kernel must
- Say what a device tree is good for, and read a simple one
- Decide whether a driver is necessary at all
:::

## Behind the counter [Core]

The kernel is a C program, too, one of the largest in the world. It is loaded when the computer starts, and then never ends. A **driver** is a part of it that knows one kind of device. Drivers can be built in, or be loaded later as a **kernel module**, a file ending in `.ko`. This is the plugin from [the last chapter](15-13-ioctl-and-plugins.md), with a table of functions and everything.

But behind the counter, other rules apply:

| | Your program | In the kernel |
|---|---|---|
| a wrong pointer | this program crashes | the whole computer can stop, or go on with damaged data |
| the C library | `printf`, `malloc`, `fopen` | none. There are other functions: `pr_info`, `kmalloc` |
| stack | 8 MB | 16 KB for each program that is just inside the kernel |
| floating point | yes | practically no |
| who calls? | `main`, one after the other | all programs at once, on all cores |
| at the end | the kernel frees everything | nobody frees anything for you |

The last-but-one line is the most important one for your code. While one program is in your `read` function, a second one can call `write` at the same moment on another core. So from the very beginning, common data needs a lock.

And the first line explains why one writes as little as possible in the kernel.

## A driver for the coffee pot [Core]

Here is the complete driver, about 80 lines. First look at it as a whole, and find the table of functions at the bottom. (In the kernel, indenting is done with tabs. And the bracket-free `if` with one line is usual there.)

```c file=cups.c part
#include <linux/fs.h>
#include <linux/ioctl.h>
#include <linux/miscdevice.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/uaccess.h>

#define CUPS_FILL _IOW('c', 1, int)

static DEFINE_MUTEX(lock);
static int cups = 2;

static ssize_t cups_read(struct file *file, char __user *buffer, size_t size, loff_t *place)
{
	char text[20];
	int length;

	mutex_lock(&lock);
	length = scnprintf(text, sizeof(text), "%d cups\n", cups);
	mutex_unlock(&lock);
	return simple_read_from_buffer(buffer, size, place, text, length);
}

static ssize_t cups_write(struct file *file, const char __user *data, size_t size, loff_t *place)
{
	int result;
	int wanted;

	result = kstrtoint_from_user(data, size, 10, &wanted);
	if (result != 0)
		return result;
	if (wanted < 1)
		return -EINVAL;
	mutex_lock(&lock);
	if (wanted > cups)
		result = -ENOSPC;
	else
		cups -= wanted;
	mutex_unlock(&lock);
	return result != 0 ? result : size;
}

static long cups_ioctl(struct file *file, unsigned int request, unsigned long argument)
{
	int more;

	if (request != CUPS_FILL)
		return -ENOTTY;
	if (copy_from_user(&more, (int __user *)argument, sizeof(more)) != 0)
		return -EFAULT;
	if (more < 1 || more > 100)
		return -EINVAL;
	mutex_lock(&lock);
	cups += more;
	mutex_unlock(&lock);
	return 0;
}

static const struct file_operations cups_operations = {
	.owner = THIS_MODULE,
	.read = cups_read,
	.write = cups_write,
	.unlocked_ioctl = cups_ioctl,
};

static struct miscdevice cups_device = {
	.minor = MISC_DYNAMIC_MINOR,
	.name = "cups",
	.fops = &cups_operations,
	.mode = 0666,
};

module_misc_device(cups_device);

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("A coffee pot that is read like a file");
```

NOT TESTED in a real kernel: for loading a module, one needs the rights of the administrator and the matching sources of the kernel. Neither was available for this book. But the file itself was compiled and tried out, with a trick that you will see in a moment.

### The table

`struct file_operations` has the same purpose as `struct plugin` in the last chapter: it is the agreed form for a table of functions. Each member is a pointer to a function that the kernel calls when a program does something with the device:

| The program calls | The kernel calls |
|---|---|
| `read(fd, ...)` | `cups_read` |
| `write(fd, ...)` | `cups_write` |
| `ioctl(fd, ...)` | `cups_ioctl` |
| something that is missing in the table | nothing. It returns a standard answer or an error |

`struct miscdevice` gives the whole thing a name. `module_misc_device` takes care that the device is registered when the module is loaded, and removed when it is unloaded. Then the file `/dev/cups` appears, with the permissions 0666. (`MISC_DYNAMIC_MINOR` means "choose a free number for this device". `THIS_MODULE` tells the kernel to whom the table belongs, so that it does not unload a module that is in use. The member for `ioctl` is called `unlocked_ioctl` for historical reasons: formerly, the kernel held one big lock during the call, and today, the driver has to look after its own.)

All functions get a `struct file *`. It stands for one *opening*, as you know it from [System calls](15-01-system-calls-and-file-descriptors.md). `loff_t *place` points to its position in the "file".

### Errors are negative numbers

A function in the kernel returns the negative number of an error, for example `-EINVAL`. You have already seen this from the other side: in [System calls](15-01-system-calls-and-file-descriptors.md), `write` without the library returned -9. The C library turns it into -1 and `errno`. Now you see where the number comes from.

### Never trust an address

The most important word in the driver is `__user`. It marks an address that comes from a program. This address can be anything: `NULL`, already freed, or, with bad intention, an address *in the kernel itself*. If the driver simply wrote `*(int *)argument`, an attacker could read or change any memory of the computer.

So one never touches such an address directly, but only with these functions:

| Function | What it does |
|---|---|
| `copy_from_user(to, from, size)` | fetches data from the program |
| `copy_to_user(to, from, size)` | brings data to the program |

Both check first whether the address really belongs to the program. They return the number of bytes that could *not* be copied, so 0 if all went well. For any other result, the driver returns `-EFAULT`.

In `cups_read` and `cups_write`, they are hidden in two ready-made helpers. `kstrtoint_from_user` fetches a text from the program and turns it into a number. `simple_read_from_buffer(buffer, size, place, text, length)` answers a `read` from a finished text with `length` bytes. It copies at most `size` bytes to the program, beginning at `*place`, moves `*place` on by this amount, and returns it. If `*place` is already at the end, it returns 0. This is why the second `read` returns 0, and `cat` ends. (`scnprintf` is like `snprintf`, but returns how many characters were really written.)

::: mental-model The customs officer
Whoever wants to bring something into the country puts it onto the table. The officer never reaches into the suitcase just because the traveller says "take the thing at the bottom left". The officer has it taken out, looks at it, checks weight and papers, and only then lets it pass. And the other way round, too, everything goes over the table.

`copy_from_user` is the table. Everything behind it, one may trust, because one has a *copy* of one's own that nobody can change any more.

**Where this breaks down:** an officer sees a suspicious person. The driver sees nothing. Each call can come from an attacker, and looks like all the others.
:::

## Trying it out without a kernel [Core]

How does one test such code without endangering the computer? The driver only knows a handful of functions of the kernel. If somebody offers functions with the same names in a normal program, the file `cups.c` can be compiled there *unchanged*. One then has all the tools of the last parts: gdb, AddressSanitizer, tests.

This is what `box.h` does, a header with about 180 lines, which belongs to this chapter. (You find it in `code/15-14-inside-the-kernel/`. It is not shown here.) A few small files such as `box/linux/fs.h` lead to it, so that even the `#include` lines in the driver fit:

```c file=box.h hidden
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
```

The program plays the kernel and the user at the same time. It calls the functions of the table, as the kernel would, and turns negative numbers into -1 and `errno`, as the C library would:

```c file=try-cups.c std=gnu17 part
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
```

```console setup="mkdir -p box/linux; for h in fs ioctl miscdevice module mutex uaccess; do echo '#include <box.h>' > box/linux/$h.h; done; echo '#include_next <linux/ioctl.h>' >> box/linux/ioctl.h; cp box.h box/box.h"
$ gcc -std=gnu17 -Wall -Wextra -Wno-unused-parameter -Wno-sign-compare -g -fsanitize=address,undefined -Ibox try-cups.c cups.c -o try-cups
$ ./try-cups
read:      7 2 cups
read:      0 
take 1     ok
take 5     No space left on device
take abc   Invalid argument
take 0     Invalid argument
fill 3     ok
unknown    Inappropriate ioctl for device
bad fill   Bad address
read:      7 4 cups
read:      0 
```

Go through the output together with the driver:

- After the first `read`, the second one returns 0: the end of the "file". `cat` would end here.
- 5 cups were too many: `ENOSPC`, "No space left on device". The name does not fit perfectly, but one chooses from the existing ones.
- `take abc` and `take 0` are refused, before anything is changed.
- An unknown `ioctl` gives `ENOTTY`. That is the message from the last chapter, and now you know the line from which it comes.
- A wrong address leads to `EFAULT`, and not to a crash.

This method has a limit: it finds mistakes in *your* logic. Whether you use the real functions of the kernel correctly, only the real kernel shows.

### With a real kernel

On a computer of your own with Linux, or better in a virtual machine, the way would be this. NOT TESTED for this book:

```
sudo apt install build-essential linux-headers-$(uname -r)
```

`Makefile` (the indented lines begin with a tab). The first line says which module is to be built. The second command starts the build system of the kernel, and `M=` tells it in which folder our sources are:

```make file=Kbuild-example.txt
obj-m := cups.o

all:
	make -C /lib/modules/$(shell uname -r)/build M=$(PWD) modules
```

```
make
sudo insmod cups.ko         load it
cat /dev/cups
echo 1 > /dev/cups
sudo rmmod cups             remove it
sudo dmesg | tail           what has the kernel written?
```

In WSL, this does not work without further ado, because the usual package with the headers does not exist for its kernel. With `lsmod`, you can see everywhere which modules are loaded.

```quiz
Q: Why does the driver not simply write `more = *(int *)argument;`?
- [ ] It would be slower :: It would even be faster.
- [x] The address comes from the program and could be wrong or malicious :: Yes. `copy_from_user` checks it, and copies.
- [ ] `argument` is not a pointer :: It is an address, stored as a number.
why: Nothing from the other side of the counter is used unchecked.
```

## Files that are none [Core]

On Linux, there are whole folders in which nothing lies on the disk. Each `read` there calls a function in the kernel:

| Folder | What is there |
|---|---|
| `/dev` | the devices |
| `/proc` | the processes, and information about the kernel |
| `/sys` | all devices, drivers and their settings, usually one value per file |

```console
$ cat /sys/class/net/lo/mtu
65536
$ stat -c "%s bytes, %F" /sys/class/net/lo/mtu
4096 bytes, regular file
$ cat /sys/class/net/lo/mtu | wc -c
6
$ stat -c "%F, numbers %Hr and %Lr" /dev/null
character special file, numbers 1 and 3
```

The file claims to have 4096 bytes, but `cat` gets 6. The size is only a standard number, because the content does not exist until somebody reads. So never trust `st_size` for such files, but read until 0.

The last line shows how the kernel finds the right driver. A device file contains no data, but two numbers. The first one (*major*) says which driver is responsible, and the second one (*minor*) which of its devices is meant.

There are three kinds of devices: **character devices** deliver a stream of bytes, like our pot, the keyboard, or a serial port. **Block devices** store data in blocks at fixed places, like disks. **Network cards** are not in `/dev` at all. They have sockets.

::: mistake Only half of the mistakes are visible
**What you see:** the module works. You unload it, and the computer stops.

**Why:** something was still registered with the kernel: a timer, a device, or a function for an *interrupt*. (An interrupt is a signal from a device to the processor: "something has happened, interrupt your work for a moment".) The kernel calls the function, but its code has disappeared. In a normal program, the end would have tidied up. In the kernel, nobody does.

**How to avoid it:** whatever is registered when loading must be given back when unloading, in the opposite order. For most things, there are functions beginning with `devm_`, for example `devm_kzalloc` for memory. What was got with them is given back automatically when the device is removed. And try out drivers in a virtual machine, never on the computer with your photos.
:::

## Who is connected here? The device tree [Core]

A USB stick introduces itself: "I am a storage device from this maker." So the kernel can choose the driver by itself. But most parts on a small board cannot do that. A temperature sensor often hangs on two wires called *I²C*, over which the processor talks to several small parts, each with an address of its own. A lamp is simply connected to one pin of the chip. Neither of them says anything by itself. The kernel cannot find out that they exist.

Earlier, this was solved with C code. For each board, there was a file in the kernel: "on this board, there is a sensor of this kind at this address".

::: bug-story A kernel for each board
In the spring of 2011, Linus Torvalds, the inventor of Linux, lost his patience. Again and again, he was sent large changes for devices with ARM processors, so for telephones, routers and small computers. When he looked at them, he found the same thing each time: long files that only listed which part was connected where on a certain board. Every maker had written its own, often by copying somebody else's.

There were two problems with this. The kernel grew and grew, without being able to do anything new. And each kernel only ran on the one board for which it had been built. For a PC, there is *one* Linux for all. For ARM, one would have needed hundreds.

He demanded that such descriptions should disappear from the kernel. The solution that was finally chosen had already existed for other processors: a description of the board in a file of its own, outside of the program code. The kernel reads it when starting. So one and the same kernel runs on many boards. For a new board, a new description is enough, as long as there are drivers for all of its parts.
:::

This description is called the **device tree**. It is a text with nodes and properties:

```
/ {
    model = "Coffee kitchen, board 1";

    i2c@40005400 {
        compatible = "example,simple-i2c";
        reg = <0x40005400 0x400>;           /* address of its registers, size */

        thermometer@48 {
            compatible = "ti,tmp102";       /* which driver fits */
            reg = <0x48>;                   /* its address on the two wires */
            interrupts = <12 2>;
        };
    };

    lamp {
        compatible = "gpio-leds";
        ready {
            gpios = <&gpio0 17 0>;          /* pin 17 */
        };
    };
};
```

(An example for reading, NOT TESTED.) Read it from the outside to the inside: a board has a connection of the kind I²C, and a thermometer hangs on it. The indentation shows what is connected to what. What the numbers mean depends on the kind of the part, and is described in the documentation of the kernel for each one. `<&gpio0 17 0>`, for example, means: the group of pins that is called `gpio0`, pin 17, no special wishes.

The most important word is **`compatible`**. It is the name by which the kernel searches for a driver. Each driver has a table with the names that it knows (`of` stands for *Open Firmware*, the older system from which the format comes):

```c
static const struct of_device_id tmp102_names[] = {
    {.compatible = "ti,tmp102"},
    { }
};
```

When a driver registers, it hands over this table, and a function that is usually called `probe`. If a name in the table agrees with one in the device tree, the kernel calls `probe`, and hands over the description of this part. The driver reads its address from it, checks whether the device answers, and registers it. So the driver knows *how* one talks to the thermometer, and the device tree *where* it is.

```flow alt="The kernel reads the device tree, finds a node with a compatible name, looks for a driver with this name in its table. If there is one, it calls probe, and the device appears. If not, the device remains unused."
The kernel reads the device tree -> A node: `compatible = "ti,tmp102"` -> Does a driver know this name?
Does a driver know this name? -yes-> `probe`: the driver sets up the device [good]
Does a driver know this name? -no-> the device stays unused [bad]
```

The text (`.dts`) is translated into a compact form (`.dtb`) with the tool `dtc`. The boot loader, the small program that starts the kernel, hands it over. On a Raspberry Pi, for example, you can look at it under `/sys/firmware/devicetree/base`. A PC normally has none. There, a different description from the maker of the board does the same job (*ACPI*).

## Do I need a driver at all? [Core]

Usually not. For the simple connections, there are finished drivers which pass everything on to normal programs:

| You want to | Without a driver of your own |
|---|---|
| talk to a sensor over I²C | `/dev/i2c-1` with `ioctl`, `read`, `write` |
| SPI | `/dev/spidev0.0` |
| switch pins | the library *libgpiod* |
| USB | the library *libusb* |
| serial devices | `/dev/ttyUSB0` ([Clocks and serial ports](15-12-clocks-and-serial-ports.md)) |
| the registers of a device of your own | `/dev/uio0` with `mmap` |
| build a file system | *FUSE*: the functions run in your program |

Write a driver only if

- the device must be answered within microseconds,
- large amounts of data must be moved without the processor (a camera, a network card),
- or many different programs should share the device, and the kernel has to keep order.

In all other cases, a normal program is easier to write, easier to test, and a mistake costs only this program.

::: in-firmware Device trees without Linux
The small operating system Zephyr uses the same format of device trees for microcontrollers. But a chip with 64 KB of memory cannot read such a description at the start. So it is already evaluated during *compiling*, and turned into constants for C. The idea remains: what is connected where stands in one file, and not scattered over the code. If you change the board, you change this file. You will need this in the part about real-time operating systems.

And even without any of this: if you write firmware, collect all pins and addresses in one single header, for example `board.h`. This is the smallest device tree in the world.
:::

::: tip Look around
All sources of the kernel can be read and searched in the browser: `elixir.bootlin.com`. Look at a small driver there, for example `drivers/char/mem.c`. In it, you find `/dev/null` and `/dev/zero`. Its `write_null` consists of a single line: `return count;`.
:::

::: wondering Why is the kernel not written in a safer language?
C was the best tool for it when it began in 1991. Many millions of lines have been added since then, and nobody can rewrite them. But since 2022, new drivers may also be written in Rust, a language whose compiler prevents many mistakes with memory. Both live side by side in the same kernel.
:::

## Waiting and interrupts [Deeper]

Our driver always answers at once. Most real ones have to wait: a key has not been pressed yet, a byte has not arrived yet. What does `read` do then?

It puts the calling program to sleep. For this, there is the **wait queue**, a list of sleepers:

```c
static DECLARE_WAIT_QUEUE_HEAD(sleepers);

/* count: how many bytes are ready. In read: */
if (wait_event_interruptible(sleepers, count > 0) != 0)
	return -ERESTARTSYS;            /* a signal came: this becomes EINTR */

/* in the interrupt function: */
count++;
wake_up_interruptible(&sleepers);
```

You know this pattern from condition variables: a condition, sleeping, waking up. And here you see the origin of `EINTR`: a signal wakes up the sleeper, and the driver breaks off the `read`.

**An interrupt function**, so the function that the kernel calls when a device reports something, **must not sleep.** It does not belong to any program that one could put to sleep. So it must not call anything that could wait: no mutex, no normal `kmalloc`, no `copy_to_user`. For common data, it uses a **spinlock**, which does not sleep, but runs in a small circle until it is free. For this reason, drivers divide their work in two halves: the *top half* fetches the data from the device as quickly as possible. The *bottom half* deals with it afterwards in peace.

You will build this division in the part about interrupts, for a chip without any operating system. It is the same there.

## Rules of the house [Expert]

- **System calls never change, but the inside does.** A program from 2005 still runs. A driver from 2005 no longer even compiles. For drivers that are in the official kernel, the developers adapt them themselves with each change. That is a good reason to offer one's own driver to the kernel project.
- **The licence:** the kernel is under the GPL. `MODULE_LICENSE("GPL")` is not a comment. Many functions are only available to modules with this line, and other modules mark the kernel as "tainted".
- **Signed modules:** with Secure Boot, the kernel only loads modules with a valid signature.
- **Tools:** the kernel has its own AddressSanitizer (*KASAN*), and a checker that finds possible deadlocks (*lockdep*). `sparse` checks whether `__user` addresses are used directly. `scripts/checkpatch.pl` criticises the style.
- **When it crashes,** the kernel writes an *oops*: registers, and the way of the calls, as in gdb. `dmesg` shows it. The driver concerned is then in an undefined state, so restart the computer.
- **eBPF** is a third way between program and driver: small programs that the kernel checks before it lets them run inside. They cannot crash, because the checker refuses everything that is not provably safe. They are used for measuring and for filtering network packets.
- **The gap between checking and using** exists here as well: if a driver reads a value twice from the program's memory, another thread of the program can change it in between. So copy once, and then only use the copy.

## Exercises [Core]

The exercises use `box.h`, the small stand-in for the kernel. Copy it from `code/15-14-inside-the-kernel/` into your folder for this chapter. The program plays both sides. `box_open(&operations)` opens the device, and `box_read`, `box_write` and `box_ioctl` behave like the functions of the C library. Compile with `gcc -std=gnu17 -pthread ex1.c -o ex1`.

::: exercise 1 Reading in small pieces
What does this program print? The device delivers the text `kernel` with its line end, so 7 characters. Think of the position that `simple_read_from_buffer` moves on.

```c file=ex1.c std=gnu17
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
```

::: hint
The table has no `write`. What does a program get for a device that cannot be written to?
:::

::: solution
```output for=ex1.c
4
kern
3
0
-1
```

First 4 characters, `kern`, then the remaining 3, and then the end. Writing fails, because the table contains no function for it. The real kernel returns `EINVAL` in this case.
:::
:::

::: exercise 2 A device that counts
Complete `counter_read`. The device `/dev/counter` delivers a number that is one larger with each *opening*, as text with a line end: `1`, then `2`, and so on. The number may only be increased for the first `read` after opening, so if `*place` is 0. Every other `read` belongs to the same text. In `file->private_data`, one can store something for this opening. Here, it is a number, hidden in the pointer. Several programs can read at the same time.

```c file=ex2-start.c std=gnu17 starter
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
```

::: hint
`file->private_data = (void *)(intptr_t)number;` and back with `(int)(intptr_t)file->private_data`.
:::

::: solution
```c file=ex2.c std=gnu17
#include <stdint.h>
#include <stdio.h>
#include "box.h"

static DEFINE_MUTEX(lock);
static int last = 0;

static ssize_t counter_read(struct file *file, char __user *buffer, size_t size,
                            loff_t *place)
{
	char text[20];
	int length;

	if (*place == 0) {
		mutex_lock(&lock);
		last++;
		file->private_data = (void *)(intptr_t)last;
		mutex_unlock(&lock);
	}
	length = scnprintf(text, sizeof(text), "%d\n", (int)(intptr_t)file->private_data);
	return simple_read_from_buffer(buffer, size, place, text, length);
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
```

```output for=ex2.c
1
2
3
```

If the number were increased in every call, `cat` with 1 byte would get a mixture: the first digit of one number and the line end of the next. A driver never knows in which pieces it will be read.
:::
:::

::: exercise 3 The endless echo
This device stores a number. Programs write it as text. But `echo 7 > /dev/number` would never end. (For the test, `write_all` gives up after 5 attempts.) Repair the driver, so that `written after 1 attempts` and `value 7` appear.

```c file=ex3-start.c std=gnu17 starter
#include <stdio.h>
#include "box.h"

static int value = 0;

static ssize_t number_write(struct file *file, const char __user *data, size_t size,
                            loff_t *place)
{
	(void)file;
	(void)place;
	return kstrtoint_from_user(data, size, 10, &value);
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
```

::: hint
What does `kstrtoint_from_user` return if all went well? And what does a program expect from `write`?
:::

::: solution
```c file=ex3.c std=gnu17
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
```

```output for=ex3.c
written after 1 attempts
value 7
```

In the kernel, 0 often means "success". But for `write`, 0 means "I have taken 0 bytes", and so the program tries again, for ever. This is a real classic among the first drivers.
:::
:::

::: exercise 4 The memo
Write a driver and its test program in `ex4.c`. The device keeps a short text of at most 15 characters. Writing replaces it, a line end at the end is not stored. Reading returns it with a line end. If the text is too long, `write` fails with `EMSGSIZE`, and the old text remains. At the beginning, the memo is empty, and reading returns only a line end. If the address is wrong, `EFAULT`.

The program treats its arguments as commands: `read` prints what a complete reading returns. `bad` calls `write` with the address `NULL` and the size 3. Everything else is written into the device with a line end added, as `echo` does. If something fails, it prints the text from `strerror`. A new opening for each command.

`./ex4 read "buy milk" read bad "much too long for the memo" read`

::: hint
First copy into a local buffer, check there, and only then change the stored text while holding the lock.
:::

::: solution
```c file=ex4.c std=gnu17 args="read 'buy milk' read bad 'much too long for the memo' read"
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
```

```output for=ex4.c

buy milk
Bad address
Message too long
buy milk
```

```output for=ex4.c args="123456789012345 read 1234567890123456 read"
123456789012345
Message too long
123456789012345
```

The length is checked *before* copying. If one copied first and checked afterwards, the array would already have overflowed: a gift for every attacker.
:::
:::

::: challenge 5 A pipe of your own
Write a driver with a ring buffer for exactly 8 bytes in `ex5.c`. What is written can be read again in the same order, by whomever.

- `write` takes as many bytes as fit, and returns their number. If nothing fits at all, it fails with `EAGAIN`.
- `read` delivers what is there, at most as much as wanted. If nothing is there, also `EAGAIN`. (The real one would put the program to sleep.)
- `ioctl` with the request `RING_COUNT`, defined as `_IOR('r', 1, int)`, tells how many bytes are waiting. Anything else gives `ENOTTY`.
- If copying fails (`EFAULT`), nothing in the ring may change.

The program treats its arguments as commands: `w:TEXT` writes TEXT and prints `wrote N`. `r:N` reads at most N bytes (1 to 100), and prints `read "..."`. `c` prints `waiting N`. For errors, it prints the text from `strerror`.

::: hint
Copying to and from the program while holding the mutex is allowed, because a mutex may sleep. With a spinlock, it would be forbidden.
:::

::: hint
At the end of the array, the data may have to be copied in two pieces. It is easier with a local array of 8 bytes in between: first copy everything there, and then byte by byte into the ring.
:::

::: solution
```c file=ex5.c std=gnu17 args="w:hello r:2 w:abcdefgh c r:100 r:1 w: c"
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
```

```output for=ex5.c
wrote 5
read "he"
wrote 5
waiting 8
read "lloabcde"
Resource temporarily unavailable
wrote 0
waiting 0
```

`w:abcdefgh` only finds room for 5 bytes, and `write` says so honestly: 5. Now you see the other side of [When reads come up short](15-02-when-reads-come-up-short.md). The driver does nothing wrong when it takes less than was offered. Dealing with it is the job of the program.
:::
:::

## Quiz [Core]

```quiz
Q: What happens when a program calls `read` for `/dev/cups`?
- [ ] The kernel reads a file from the disk :: There is no content on the disk.
- [x] The kernel calls the function that stands under `.read` in the table of the driver :: Yes. The driver makes up the answer in this moment.
- [ ] The driver sends a signal to the program :: The answer comes as the return value.
why: A device file is a name for a table of functions.

Q: A driver gets a pointer from a program. What may it do with it?
- [ ] use it directly, the program knows what it does :: It may be wrong, or an attack.
- [ ] check it for `NULL`, and then use it :: There are many other wrong addresses.
- [x] only copy with `copy_from_user` and `copy_to_user` :: Yes, and return `-EFAULT` if this fails.
why: Only these functions check whether the memory really belongs to the program.

Q: What is the device tree good for?
- [x] It tells the kernel which parts are connected where on a board :: Yes. They cannot say it themselves.
- [ ] It contains the drivers :: These are in the kernel or in modules.
- [ ] It is the folder `/dev` :: This one only comes into being afterwards.
why: The driver knows how, and the device tree knows where.

Q: You want to read a temperature sensor over I²C every second. What do you write?
- [ ] a kernel module :: Possible, but unnecessarily difficult and dangerous.
- [ ] a device tree with C code :: A device tree contains no code.
- [x] a normal program that uses `/dev/i2c-1` :: Yes. The finished driver passes everything on.
why: As little as possible in the kernel.

Q: A device reports something, and the kernel calls the interrupt function of the driver. Why must this one not lock a mutex?
- [ ] A mutex is too slow :: The time is not the reason.
- [x] It could have to sleep, and there is nobody whom one could put to sleep :: Yes. That is what a spinlock is for.
- [ ] Interrupts have no common data :: They nearly always have some.
why: Only a program can sleep. The interrupt function does not belong to any.
```

::: summary
- A driver is a table of functions behind a file name. `read` in the program becomes a call of `.read` in the driver.
- In the kernel, there is no C library and little stack, and a mistake can stop the whole computer. Everything can happen at the same time.
- Addresses from programs are only used with `copy_from_user` and `copy_to_user`. Errors are negative numbers.
- The device tree describes the board. With `compatible`, the kernel finds the driver that fits.
- For most purposes, a normal program with a finished driver is enough.

| In the kernel | Known from the other side |
|---|---|
| `return -EINVAL;` | -1, and `errno` is `EINVAL` |
| `return size;` from `write` | everything was written |
| `return 0;` from `read` | the end of the file |
| `struct file_operations` | what one can do with the descriptor |
| `kmalloc`, `kfree` | `malloc`, `free` |
| `pr_info` | `printf`, visible with `dmesg` |
| `insmod`, `rmmod`, `lsmod` | load, unload and list modules |
:::

With this, you know both sides of the counter. In the last chapter of this part, everything comes together: your thermostat gets a door to the network, and works off many things at once. After that, in Part 16, the kernel disappears. Then there is only your program and the bare chip.
