# ioctl and plugins

In 1998, the company Valve published the game Half-Life. In early 1999, Minh Le, a student, wanted to make a completely different game out of it: police against terrorists, two teams on the network. He did not work at Valve, and did not have the source code of the game's engine, the part that draws the world and moves the figures.

He did not need it. The programmers of Half-Life had divided their program into two parts. The engine was one file. The *rules* of the game, so what a weapon does, when somebody dies, who wins, were in a second file, a library. When the engine was started, it loaded this library from a folder, and the player could choose a different folder at the start. In April 1999, Valve published the source code of this second part, so that everybody could see which functions the engine expected there.

So Minh Le and Jess Cliffe wrote other rules, compiled them into a library of their own, and put it into a new folder. The engine loaded it, and did not notice any difference. The new game was called Counter-Strike. It became so popular that Valve bought it, and employed its makers.

A program that loads a part of itself only while it is running can do things its makers never thought of. In C, this needs three functions. In this chapter, you will build such a program. And in the second half, you will see how the kernel solves a related problem: how can *one* interface be enough for devices that did not even exist when it was designed?

::: goals
- Load a library while the program is running, and call a function in it
- Design a plugin interface that survives changes
- Avoid the typical mistakes with types, versions and unloading
- Ask devices for special things with `ioctl`
- Say when a table of functions is a good idea
:::

## Calling a function by its name [Core]

Normally, the linker connects a call with its function, before the program starts. With **`dlopen`**, you do it yourself, at any time:

| Function | What it does |
|---|---|
| `dlopen(file, RTLD_NOW)` | loads a library. Returns a *handle*, a pointer that stands for this library, or `NULL` for an error |
| `dlsym(handle, "name")` | searches for a function or variable, and returns its address |
| `dlerror()` | a text about the last error, or `NULL` if there was none |
| `dlclose(handle)` | gives the library back |

This program loads the mathematical library of the system, and searches for a function whose name is only known at run time:

```c file=byname.c std=gnu17
#include <dlfcn.h>
#include <stdio.h>

static void call(void *library, const char *name, double x)
{
    double (*function)(double) = NULL;

    *(void **)&function = dlsym(library, name);
    if (function == NULL) {
        printf("%s: not found\n", name);
        return;
    }
    printf("%s(%.1f) = %.4f\n", name, x, function(x));
}

int main(void)
{
    void *library = dlopen("libm.so.6", RTLD_NOW);

    if (library == NULL) {
        printf("%s\n", dlerror());
        return 1;
    }
    call(library, "sqrt", 2.0);
    call(library, "cos", 0.0);
    call(library, "guess", 1.0);
    dlclose(library);
    return 0;
}
```

```output for=byname.c
sqrt(2.0) = 1.4142
cos(0.0) = 1.0000
guess: not found
```

Look at the strange line with `*(void **)&function`. `dlsym` returns a `void *`, but we need a pointer to a *function*. The C standard does not permit this conversion, because on some machines, the two kinds of pointers have different sizes. POSIX requires that it works. So one goes a roundabout way: `&function` is the address of our variable. We treat it as the address of a `void *`, and store the result there. This is the way from the POSIX documentation, and it avoids the warning of the compiler with `-Wpedantic`.

(If one loads the same library twice, it is not loaded a second time. One gets the same handle again, and has to call `dlclose` twice.)

`RTLD_NOW` means: check at once whether everything that the library needs is there. With `RTLD_LAZY`, a missing function is only noticed when it is called for the first time. Then the program ends in the middle of its work. So take `RTLD_NOW`.

::: mistake Nobody checks the type
```c file=wrongtype.c std=gnu17 broken sanitize-off="the call has the wrong type on purpose"
#include <dlfcn.h>
#include <stdio.h>

int main(void)
{
    void *library = dlopen("libm.so.6", RTLD_NOW);
    double (*power)(double) = NULL;             /* wrong: pow needs two */

    if (library == NULL) {
        return 1;
    }
    *(void **)&power = dlsym(library, "pow");
    if (power != NULL) {
        printf("%s\n", power(2.0) == 8.0 ? "8" : "not 8, and nobody has warned me");
    }
    dlclose(library);
    return 0;
}
```

```output for=wrongtype.c
not 8, and nobody has warned me
```

**What you see:** no warning, no error message, but a wrong result, or a crash.

**Why:** the library only contains the *name* and the address. How many arguments the function needs, and of which types, is not stored anywhere. `dlsym` cannot check it, and neither can the compiler. The call is undefined behaviour.

**How to avoid it:** search for as few names as possible by hand. Best of all, a single one, as in the next section. All others are then in a structure whose type the compiler knows.
:::

## A program with plugins [Core]

We build a program that changes texts. Which changes there are, it does not know. It loads them as **plugins** from files. For this, both sides need a common header. It describes what a plugin has to offer:

```c file=plugin.h
#ifndef PLUGIN_H
#define PLUGIN_H

#include <stddef.h>

/* Increase this with every change of struct plugin. */
enum { PLUGIN_VERSION = 1 };

struct plugin {
    int version;                /* must be PLUGIN_VERSION. Always the first member */
    const char *name;
    const char *help;
    void (*change)(char *text);         /* must not make it longer */
};

/* Each plugin has exactly one public function with this name. */
const struct plugin *plugin_info(void);

#endif
```

A plugin is then quite short:

```c file=loud.c part
#include <ctype.h>
#include "plugin.h"

static void change(char *text)
{
    for (; *text != '\0'; text++) {
        *text = (char)toupper((unsigned char)*text);
    }
}

const struct plugin *plugin_info(void)
{
    static const struct plugin info = {
        .version = PLUGIN_VERSION, .name = "loud",
        .help = "everything in capital letters", .change = change
    };

    return &info;
}
```

```c file=mirror.c part
#include <string.h>
#include "plugin.h"

static void change(char *text)
{
    size_t length = strlen(text);

    for (size_t i = 0; i < length / 2; i++) {
        char c = text[i];

        text[i] = text[length - 1 - i];
        text[length - 1 - i] = c;
    }
}

const struct plugin *plugin_info(void)
{
    static const struct plugin info = {
        .version = PLUGIN_VERSION, .name = "mirror",
        .help = "from back to front", .change = change
    };

    return &info;
}
```

Both have a function `change` and a function `plugin_info`. That is no problem: `change` is `static`, and `plugin_info` is searched for in each library separately. The main program:

```c file=host.c std=gnu17 build-only
#include <dlfcn.h>
#include <stdio.h>
#include "plugin.h"

/* NULL if it cannot be used, with a message. */
static const struct plugin *load(const char *file)
{
    void *library = dlopen(file, RTLD_NOW);
    const struct plugin *(*get_info)(void) = NULL;

    if (library == NULL) {
        fprintf(stderr, "%s\n", dlerror());
        return NULL;
    }
    *(void **)&get_info = dlsym(library, "plugin_info");
    if (get_info == NULL) {
        fprintf(stderr, "%s: this is not a plugin\n", file);
        dlclose(library);
        return NULL;
    }

    const struct plugin *p = get_info();

    if (p->version != PLUGIN_VERSION) {
        fprintf(stderr, "%s: version %d, but I need %d\n", file, p->version, PLUGIN_VERSION);
        dlclose(library);
        return NULL;
    }
    return p;                   /* the library stays loaded until the end */
}

int main(int argc, char *argv[])
{
    char text[] = "Hello Plugin";

    for (int i = 1; i < argc; i++) {
        const struct plugin *p = load(argv[i]);

        if (p != NULL) {
            p->change(text);
            printf("%-8s %-32s %s\n", p->name, p->help, text);
        }
    }
    return 0;
}
```

```console setup="gcc -std=gnu17 host.c -o host"
$ gcc -std=c17 -shared -fPIC loud.c -o loud.so
$ gcc -std=c17 -shared -fPIC mirror.c -o mirror.so
$ ./host ./loud.so ./mirror.so
loud     everything in capital letters    HELLO PLUGIN
mirror   from back to front               NIGULP OLLEH
$ ./host libm.so.6
libm.so.6: this is not a plugin
$ ./host ./missing.so
./missing.so: cannot open shared object file: No such file or directory
```

If you write a third plugin tomorrow, you do not need to compile `host` again. You do not even need its source code, only `plugin.h`.

```flow alt="The host loads a file with dlopen. Has it worked? Does it contain plugin_info? Is the version right? Only then its functions are used."
`dlopen` -> Is it loaded?
Is it loaded? -yes-> Is there `plugin_info`? -yes-> Is the version right? -yes-> use its table of functions [good]
Is it loaded? -no-> report `dlerror()` [bad]
Is there `plugin_info`? -no-> not a plugin [bad]
Is the version right? -no-> refuse it [bad]
```

::: mental-model The power socket
Whoever builds a house does not know which devices will be plugged in later. So the wall has a socket: a fixed form, a fixed voltage. Every device whose plug fits works, also one that was invented thirty years later. The house does not have to be rebuilt.

`plugin.h` is the standard for the socket, and the structure with the functions is the plug.

**Where this breaks down:** a wrong plug does not fit into the socket. A plugin with a wrong structure fits perfectly, and only then destroys something. That is why the version number is checked.
:::

### What makes an interface last

- **The version comes first, and stays first.** If the structure gets a new member, the program can still recognise old plugins, because the first member is always in the same place.
- **Only one name is searched for.** Everything else is in the structure, and the compiler checks the types.
- **Whoever reserves memory also frees it.** If a plugin returns memory from `malloc`, it should also offer the function that frees it.
- **What may the plugin do, and what not?** This is in comments: "must not make it longer". Nobody else can check it.

::: mistake Unloading while somebody still uses it
**What you see:** a crash at an address that belongs to no function of your program. Often only at the very end.

**Why:** after `dlclose`, the code and the constants of the library have disappeared from memory. But somewhere, a pointer to them is left: a function, a text such as `p->name`, or a thread that is still running in it.

**How to avoid it:** in most programs, one simply never unloads plugins, as in `host.c`. The system tidies up at the end. If you must unload, first give back everything that comes from the plugin.
:::

**One word about safety:** a plugin is not a guest in a separate room. It runs in your process, and may do everything that your program may do: read all files, change all variables. So only load what you trust, and never from a folder in which everybody may write. If strangers are to write extensions, let them run in a process of their own, with a pipe between you.

::: tip Names with and without a slash
`dlopen("./loud.so", ...)` takes exactly this file. `dlopen("loud.so", ...)`, without a slash, searches in the folders of the system, and *not* in the current one. This is the reason for most messages of the kind "cannot open shared object file", although the file is there.
:::

## ioctl: the system call for everything else [Core]

`read` and `write` fit nearly everything: files, pipes, sockets, serial ports. But a terminal also has a *size*. A disk has a number of sectors, a camera has a brightness, a network card has an address. Each kind of device has special wishes that fit nowhere.

So there is one more system call: `ioctl`, *input/output control*. It gets a descriptor, a number for the wish, and usually an address for the data:

```c
int ioctl(int fd, unsigned long request, ...);
```

The kernel does not know the meaning of the number. It passes the call on to the driver that is responsible for this descriptor. You know this pattern: it is a plugin, only within the kernel. Each driver has a table of functions, and `ioctl` is one of them.

How large is the terminal? Here, we use a pseudo-terminal from [the last chapter](15-12-clocks-and-serial-ports.md), so that the result is always the same:

```c file=window.c std=gnu17
#include <errno.h>
#include <pty.h>
#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>
#include <unistd.h>

static void show_size(const char *what, int fd)
{
    struct winsize size = {0};

    if (ioctl(fd, TIOCGWINSZ, &size) == -1) {
        printf("%s: %s\n", what, strerror(errno));
        return;
    }
    printf("%s: %d columns, %d rows\n", what, size.ws_col, size.ws_row);
}

int main(void)
{
    struct winsize size = {.ws_row = 25, .ws_col = 80};
    int device = -1;
    int terminal = -1;
    int ends[2];

    if (openpty(&device, &terminal, NULL, NULL, &size) == -1 || pipe(ends) == -1) {
        return 1;
    }
    show_size("terminal", terminal);
    size.ws_col = 132;
    ioctl(device, TIOCSWINSZ, &size);           /* somebody pulls at the window */
    show_size("terminal", terminal);
    show_size("pipe", ends[0]);
    return 0;
}
```

```output for=window.c
terminal: 80 columns, 25 rows
terminal: 132 columns, 25 rows
pipe: Inappropriate ioctl for device
```

`ws_col` is the number of columns, and `ws_row` the number of rows. The names have a system: `TIOC` stands for *terminal ioctl*, then `G` for *get* or `S` for *set*, and `WINSZ` for *window size*. For your real terminal, take `STDOUT_FILENO`. If somebody pulls at the window, your program gets the signal `SIGWINCH`, and can ask again.

The last line shows the error if a driver does not understand a wish: `ENOTTY`, with the odd text "Inappropriate ioctl for device". You know its story from [Errno and reporting errors](09-15-errno-and-reporting-errors.md).

Two more examples, for quite different kinds of descriptors. `FIONREAD` asks how many bytes are waiting. `SIOCGIFADDR` asks for the address of a network card. For this, one writes its name into a `struct ifreq` (*interface request*), and the kernel writes the answer into the same structure. `lo` is the card that exists only in software, and through which the computer talks to itself:

```c file=wishes.c std=gnu17
#include <arpa/inet.h>
#include <net/if.h>
#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <unistd.h>

int main(void)
{
    int ends[2];
    int waiting = 0;

    /* How many bytes are waiting in a pipe? */
    if (pipe(ends) == -1 || write(ends[1], "hello", 5) != 5) {
        return 1;
    }
    if (ioctl(ends[0], FIONREAD, &waiting) == 0) {
        printf("%d bytes are waiting\n", waiting);
    }

    /* Which address does the network card "lo" have? */
    int fd = socket(AF_INET, SOCK_DGRAM, 0);
    struct ifreq wish = {0};

    strcpy(wish.ifr_name, "lo");
    if (fd != -1 && ioctl(fd, SIOCGIFADDR, &wish) == 0) {
        struct sockaddr_in address;

        memcpy(&address, &wish.ifr_addr, sizeof address);
        printf("lo has the address %s\n", inet_ntoa(address.sin_addr));
    }
    return 0;
}
```

```output for=wishes.c
5 bytes are waiting
lo has the address 127.0.0.1
```

Which wishes a device knows is in its manual page (`man 4 tty`, `man 7 netdevice`) or in the header of its driver. And there, too, nobody checks whether your address points to the right structure. A wrong number or a wrong structure can overwrite memory.

```quiz
Q: `ioctl(fd, TIOCGWINSZ, &size)` fails with `ENOTTY`. What is the most likely reason?
- [ ] The window is too small :: Then it would report a small size.
- [x] `fd` does not lead to a terminal, but for example to a file :: Yes. The output has been redirected.
- [ ] The descriptor is closed :: This would be `EBADF`.
why: Only the driver for terminals understands this wish. So always have a value ready for the other case, for example 80 columns.
```

::: in-firmware Tables of functions everywhere
The pattern "structure with pointers to functions" is how one builds firmware that runs on several boards. There is a `struct display` with `draw` and `clear`, and one table for each kind of display. The rest of the program only knows the table. This is exactly the plugin from above, only that the linker already puts everything together. Loading libraries at run time does not exist on small chips, because there is no loader.

On devices with Linux, `ioctl` is the door to the hardware. Over `/dev/i2c-1`, one chooses a chip with `ioctl(fd, I2C_SLAVE, 0x48)`, and then talks to it with `read` and `write`. Over `/dev/spidev0.0`, one sends and receives at the same time with `ioctl(fd, SPI_IOC_MESSAGE(1), &transfer)`. (Not tested for this chapter, because no such device was connected.)
:::

::: wondering Why not a separate system call for each wish?
Because system calls are for ever: once there, never removed. There are about 400 of them on Linux, and thousands of `ioctl` numbers. Many kernel developers do not like `ioctl` all the same, because nobody has an overview. Newer interfaces therefore often use small text files. Try `cat /sys/class/net/lo/mtu`. This is the largest packet size of this network card. With `ioctl`, one would need the number `SIOCGIFMTU` and a structure for it.
:::

## What is in the number, and a trick with the loader [Deeper]

**The numbers of `ioctl`** are not simply counted up. Most of them are made with the macros `_IOR` (read), `_IOW` (write) and `_IOWR`, and contain four pieces of information: the direction of the data, the size of the structure, a letter for the kind of device, and a running number. The macros `_IOC_...` take them out again. As an example, the wish to read the hardware clock of the computer:

```c file=number.c std=gnu17
#include <linux/rtc.h>
#include <stdio.h>
#include <sys/ioctl.h>

int main(void)
{
    unsigned long n = RTC_RD_TIME;      /* _IOR('p', 0x09, struct rtc_time) */

    printf("number    0x%08lx\n", n);
    printf("direction %s\n", _IOC_DIR(n) == _IOC_READ ? "from the driver to me" : "other");
    printf("size      %lu, and sizeof is %zu\n", _IOC_SIZE(n), sizeof(struct rtc_time));
    printf("kind      '%c'\n", (int)_IOC_TYPE(n));
    printf("running   %lu\n", _IOC_NR(n));
    return 0;
}
```

```output for=number.c
number    0x80247009
direction from the driver to me
size      36, and sizeof is 36
kind      'p'
running   9
```

So the driver can check whether the size of the structure is right. If a member is added later, the number changes automatically, and an old program does not accidentally use a new structure. Old numbers such as `TIOCGWINSZ` (0x5413) come from the time before this idea.

**`LD_PRELOAD`.** The loader takes the *first* function with the right name that it finds. With this environment variable, one can put a library of one's own in front of all others. So one can exchange functions in a finished program, without its source code. This is useful for testing:

```c file=calm.c std=gnu17 part
/* In place of the real rand: always the same number. */
int rand(void)
{
    return 4;
}
```

```c file=dice.c build-only
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

int main(void)
{
    srand((unsigned)time(NULL));
    printf("%d %d %d\n", rand() % 6 + 1, rand() % 6 + 1, rand() % 6 + 1);
    return 0;
}
```

```console setup="gcc -std=c17 dice.c -o dice"
$ gcc -shared -fPIC calm.c -o calm.so
$ LD_PRELOAD=./calm.so ./dice
5 5 5
$ LD_PRELOAD=./calm.so ./dice
5 5 5
```

If the new function also wants to call the old one, for example in order to count the calls, it gets its address with `dlsym(RTLD_NEXT, "rand")`. In this way, there are tools that watch every `malloc`. With programs that are linked statically, and with those that run with special rights, `LD_PRELOAD` has no effect.

## How the loader works [Expert]

- **Functions that run on their own:** a function with `__attribute__((constructor))` in a library already runs during `dlopen`, before `dlsym`. Some plugins register themselves in this way. It also means that already *loading* an untrusted library is dangerous, and not only calling it.
- **The other direction:** a plugin can call functions of the main program only if this was linked with `-rdynamic`. A cleaner way is a second structure, with functions that the program offers, which one hands over to the plugin at the beginning.
- **`RTLD_LOCAL` and `RTLD_GLOBAL`:** normally, the names of a plugin are invisible for others. With `RTLD_GLOBAL`, later libraries can use them. This leads to surprises as soon as two plugins have the same name for different things.
- **The counter:** `dlopen` for the same file twice loads it only once, and returns the same handle. It is only removed after the second `dlclose`. Libraries with thread-local variables are sometimes never removed at all.
- **Memory and files from the other side:** the program may `free` what the plugin has reserved with `malloc`, because both use the same C library. On Windows, two libraries can have two *different* C libraries, and then `free` in the wrong one leads to a crash. A further reason for the rule "whoever reserves also frees".
- **Drivers in the kernel** work in the same way: `.ko` files are loaded into the running kernel with `insmod`. The next chapter shows one.

## Exercises [Core]

::: exercise 1 Found or not?
Which five lines does this program print?

```c file=ex1.c std=gnu17
#include <dlfcn.h>
#include <stdio.h>

int main(void)
{
    void *a = dlopen("libm.so.6", RTLD_NOW);
    void *b = dlopen("libm.so.6", RTLD_NOW);
    void *c = dlopen("./no-such-library.so", RTLD_NOW);

    printf("%d\n", a != NULL);
    printf("%d\n", a == b);
    printf("%d\n", c != NULL);
    printf("%d\n", dlerror() != NULL);
    printf("%d\n", dlerror() != NULL);
    dlclose(b);
    dlclose(a);
    return 0;
}
```

::: hint
The last two lines are the same call. `dlerror` tells you about an error only once.
:::

::: solution
```output for=ex1.c
1
1
0
1
0
```

- The library is there, and loading it twice gives the same handle.
- The third one is missing.
- The first `dlerror` reports this, and forgets it at the same time. The second one has nothing more to say.
:::
:::

::: exercise 2 A calculator that knows no functions
Complete the program. `./ex2 NAME X` searches for a function `double NAME(double)` in the mathematical library, and prints `NAME(X) = RESULT` with four decimal places. If the name does not exist, it prints `NAME: unknown`, and returns 1.

```c file=ex2-start.c std=gnu17 starter
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char *argv[])
{
    if (argc != 3) {
        fprintf(stderr, "Usage: ex2 NAME X\n");
        return 2;
    }

    double x = strtod(argv[2], NULL);

    /* TODO */
    printf("%s(%g) = %.4f\n", argv[1], x, 0.0);
    return 0;
}
```

::: hint
The pattern is in `byname.c`. X is printed with `%g`.
:::

::: solution
```c file=ex2.c std=gnu17 args="cbrt 27"
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char *argv[])
{
    if (argc != 3) {
        fprintf(stderr, "Usage: ex2 NAME X\n");
        return 2;
    }

    double x = strtod(argv[2], NULL);
    void *library = dlopen("libm.so.6", RTLD_NOW);
    double (*function)(double) = NULL;

    if (library == NULL) {
        fprintf(stderr, "%s\n", dlerror());
        return 1;
    }
    *(void **)&function = dlsym(library, argv[1]);
    if (function == NULL) {
        printf("%s: unknown\n", argv[1]);
        dlclose(library);
        return 1;
    }
    printf("%s(%g) = %.4f\n", argv[1], x, function(x));
    dlclose(library);
    return 0;
}
```

```output for=ex2.c
cbrt(27) = 3.0000
```

```output for=ex2.c args="floor -2.5"
floor(-2.5) = -3.0000
```

```output for=ex2.c args="nothing 1" exit=1
nothing: unknown
```

`./ex2 pow 2` also calls something, but with one argument too few. Nobody can prevent this here. For a real calculator, one would have a table with the permitted names.
:::
:::

::: exercise 3 The wrong number
The program calls `abs` from the C library, found by its name. For -7, it should print 7, but it prints something else. Find out what is wrong with the declaration, and what follows from it. `man 3 abs` tells you what the function really looks like.

```c file=ex3-start.c std=gnu17 starter
#include <dlfcn.h>
#include <stdio.h>

int main(void)
{
    void *library = dlopen("libc.so.6", RTLD_NOW);
    double (*absolute)(double) = NULL;

    if (library == NULL) {
        return 1;
    }
    *(void **)&absolute = dlsym(library, "abs");
    if (absolute != NULL) {
        printf("%.0f\n", absolute(-7.0));
    }
    dlclose(library);
    return 0;
}
```

::: hint
Where does a `double` travel when calling a function, and where an `int`? (See [Reading assembly](13-15-reading-assembly.md).)
:::

::: solution
```c file=ex3.c std=gnu17
#include <dlfcn.h>
#include <stdio.h>

int main(void)
{
    void *library = dlopen("libc.so.6", RTLD_NOW);
    int (*absolute)(int) = NULL;

    if (library == NULL) {
        return 1;
    }
    *(void **)&absolute = dlsym(library, "abs");
    if (absolute != NULL) {
        printf("%d\n", absolute(-7));
    }
    dlclose(library);
    return 0;
}
```

```output for=ex3.c
7
```

`abs` is `int abs(int)`. The wrong program puts -7.0 into a register for floating point numbers. `abs` looks into the register for integers, and finds there whatever happens to be in it. The result also travels in different registers. With a normal `#include <stdlib.h>` and a direct call, the compiler would have converted the number, and everything would have been right.
:::
:::

::: exercise 4 In the middle, please
Write `ex4.c`. It prints its arguments, joined with one space, centred in the terminal: so with spaces in front of them. If the number of free places is odd, the smaller half is on the left. If the text is wider than the terminal, it begins at the left edge. Without arguments, it prints an empty line.

It finds out the width in this order: first the environment variable `COLUMNS`, if it is a number from 1 to 1000. Then `ioctl` on standard output, if it works and gives more than 0. Otherwise 80.

Try it: `COLUMNS=20 ./ex4 Hello World`, and then without `COLUMNS`, while changing the size of the window.

::: hint
`printf("%*s", n, "")` prints n spaces.
:::

::: solution
```c file=ex4.c std=gnu17 args="Hello World" env="COLUMNS=20"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <unistd.h>

enum { USUAL = 80, WIDEST = 1000 };

static int terminal_width(void)
{
    const char *text = getenv("COLUMNS");
    struct winsize size = {0};

    if (text != NULL) {
        char *end = NULL;
        long n = strtol(text, &end, 10);

        if (end != text && *end == '\0' && n >= 1 && n <= WIDEST) {
            return (int)n;
        }
    }
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &size) == 0 && size.ws_col > 0) {
        return size.ws_col;
    }
    return USUAL;
}

int main(int argc, char *argv[])
{
    size_t width = (size_t)terminal_width();
    size_t length = argc > 1 ? (size_t)argc - 2 : 0;    /* the spaces */

    for (int i = 1; i < argc; i++) {
        length += strlen(argv[i]);
    }
    if (length < width) {
        printf("%*s", (int)((width - length) / 2), "");
    }
    for (int i = 1; i < argc; i++) {
        printf("%s%s", i > 1 ? " " : "", argv[i]);
    }
    printf("\n");
    return 0;
}
```

```output for=ex4.c
    Hello World
```

```output for=ex4.c args="abc" env="COLUMNS=8"
  abc
```

```output for=ex4.c args="too long for this" env="COLUMNS=5"
too long for this
```

If you pipe the output into a file, `ioctl` fails with `ENOTTY`, and the 80 counts. Many programs do it exactly like this.
:::
:::

::: challenge 5 A chain of plugins
Write `ex5.c`. `./ex5 PLUGIN...` loads all plugins (with `plugin.h` from this chapter) *before* it begins to work. If one of them cannot be used, it prints a message to stderr, and returns 1. Then it reads lines from standard input, sends each one through all plugins in the order of the arguments, and prints the result. At most 10 plugins, and at most 500 characters per line. A longer line is dealt with in pieces, as if they were several lines. The `\n` is not given to the plugins. Without arguments, or with more than 10: `Usage: ex5 PLUGIN...` on stderr and 2. At the end, it closes all libraries, after nobody uses them any more.

Write a plugin of your own for it: `rot13.c`. Each letter is replaced by the one 13 places further on in the alphabet, beginning again at `a` after `z`. Capital letters remain capital, and everything else stays as it is. Applied twice, it gives the original text.

::: hint
You need two arrays: one with the handles from `dlopen`, and one with the pointers to `struct plugin`.
:::

::: solution
```c file=rot13.c part
#include "plugin.h"

static void change(char *text)
{
    for (; *text != '\0'; text++) {
        if (*text >= 'a' && *text <= 'z') {
            *text = (char)('a' + (*text - 'a' + 13) % 26);
        } else if (*text >= 'A' && *text <= 'Z') {
            *text = (char)('A' + (*text - 'A' + 13) % 26);
        }
    }
}

const struct plugin *plugin_info(void)
{
    static const struct plugin info = {
        .version = PLUGIN_VERSION, .name = "rot13",
        .help = "each letter 13 places further", .change = change
    };

    return &info;
}
```

```c file=ex5.c std=gnu17 args="" exit=2
#include <dlfcn.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include "plugin.h"

enum { MOST = 10, LINE = 500 };

struct chain {
    void *libraries[MOST];
    const struct plugin *plugins[MOST];
    int count;
};

static bool add(struct chain *c, const char *file)
{
    const struct plugin *(*get_info)(void) = NULL;
    void *library = dlopen(file, RTLD_NOW);

    if (library == NULL) {
        fprintf(stderr, "ex5: %s\n", dlerror());
        return false;
    }
    c->libraries[c->count] = library;
    *(void **)&get_info = dlsym(library, "plugin_info");
    c->plugins[c->count] = get_info != NULL ? get_info() : NULL;
    c->count++;                                 /* from now on, it must be closed */
    if (get_info == NULL || c->plugins[c->count - 1]->version != PLUGIN_VERSION) {
        fprintf(stderr, "ex5: %s: not a plugin for this version\n", file);
        return false;
    }
    return true;
}

static void close_all(struct chain *c)
{
    while (c->count > 0) {
        c->count--;
        dlclose(c->libraries[c->count]);
    }
}

static void work(const struct chain *c)
{
    char line[LINE + 2];                        /* + '\n' and 0 */

    while (fgets(line, sizeof line, stdin) != NULL) {
        line[strcspn(line, "\n")] = '\0';
        for (int i = 0; i < c->count; i++) {
            c->plugins[i]->change(line);
        }
        printf("%s\n", line);
    }
}

int main(int argc, char *argv[])
{
    struct chain c = {.count = 0};
    bool ok = true;

    if (argc < 2 || argc > MOST + 1) {
        fprintf(stderr, "Usage: ex5 PLUGIN...\n");
        return 2;
    }
    for (int i = 1; i < argc && ok; i++) {
        ok = add(&c, argv[i]);
    }
    if (ok) {
        work(&c);
    }
    close_all(&c);
    return ok ? 0 : 1;
}
```

```output for=ex5.c
Usage: ex5 PLUGIN...
```

```output for=ex5.c args="libm.so.6" input="" exit=1
ex5: libm.so.6: not a plugin for this version
```

```console setup="gcc -std=gnu17 ex5.c -o ex5; for p in loud mirror rot13; do gcc -std=c17 -shared -fPIC $p.c -o $p.so; done"
$ echo "Hello World" | ./ex5 ./rot13.so
Uryyb Jbeyq
$ echo "Hello World" | ./ex5 ./rot13.so ./rot13.so
Hello World
$ echo "Hello World" | ./ex5 ./loud.so ./mirror.so ./rot13.so
QYEBJ BYYRU
```

All plugins are loaded before the first line is read. So a mistake is noticed at the start, and not in the middle of the work.
:::
:::

## Quiz [Core]

```quiz
Q: What does `dlsym` return?
- [x] an address, without any information about the type :: Yes. You must know yourself what is there.
- [ ] a function that checks its arguments :: Nobody checks them.
- [ ] a copy of the function :: It stays where it is.
why: That is why one looks for only one name, and puts everything else into a structure.

Q: Why does `struct plugin` begin with a version?
- [ ] so that it can be sorted :: Nobody sorts it.
- [ ] because `dlopen` asks for it :: `dlopen` knows nothing about your structure.
- [x] so that a plugin that was compiled for another form of the structure is noticed :: Yes, before a member is read from the wrong place.
why: The first member never moves, so one can always read it.

Q: `dlopen("loud.so", RTLD_NOW)` fails, although `loud.so` lies in the current folder. Why?
- [ ] The file must begin with `lib` :: This is only a custom, and important for `-l`.
- [x] Without a slash, only the folders of the system are searched :: Yes. `./loud.so` helps.
- [ ] `RTLD_NOW` is wrong :: It is the right choice.
why: A name with a slash is a path, without one it is searched for.

Q: What does the kernel do with an `ioctl` number that it does not know?
- [ ] It ends the program :: It only returns an error.
- [x] It gives it to the driver, and if this one does not know it either, there is `ENOTTY` :: Yes.
- [ ] It ignores it, and returns 0 :: Then nobody would notice the mistake.
why: The number only has a meaning together with the driver behind the descriptor.

Q: A plugin crashes. What happens to the main program?
- [ ] nothing, plugins are separated :: They run in the same process.
- [ ] `dlerror` reports it :: This is only about loading.
- [x] It crashes, too :: Yes. If you do not want that, let the plugin run in a process of its own.
why: A loaded library is a part of your program, with all rights and all consequences.
```

::: summary
- `dlopen` loads a library at run time, `dlsym` finds a name in it. Nobody checks types.
- A good plugin interface: one public function that returns a structure with a version and pointers to functions.
- Plugins run in your process, with all rights. Load only what you trust, and normally never unload.
- `ioctl` sends a special wish to the driver behind a descriptor. The number says which wish, and the data is in a structure.
- `ENOTTY` means: this device does not know this wish.

| Task | Code |
|---|---|
| load | `void *h = dlopen("./x.so", RTLD_NOW);` |
| find a function | `*(void **)&f = dlsym(h, "name");` |
| report an error | `dlerror()` |
| build a plugin | `gcc -shared -fPIC x.c -o x.so` |
| size of the terminal | `ioctl(STDOUT_FILENO, TIOCGWINSZ, &size)` |
| how much is waiting? | `ioctl(fd, FIONREAD, &count)` |
| exchange a function for testing | `LD_PRELOAD=./mine.so ./program` |
:::

For a whole part, you have been standing at the counter and handing in requests. But who sits behind it? What does a driver look like that answers a `read` or an `ioctl`? In the last chapter of this part, we go round the counter: [Inside the kernel](15-14-inside-the-kernel.md).
