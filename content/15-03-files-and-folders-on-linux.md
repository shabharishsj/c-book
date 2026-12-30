# Files and folders on Linux

Somebody wants to protect a file, and takes away all permissions from it. Now nobody may read or change it, not even the owner:

```console
$ echo "very important" > secret.txt
$ chmod 000 secret.txt
$ cat secret.txt
cat: secret.txt: Permission denied
$ truncate -s 0 secret.txt
truncate: cannot open 'secret.txt' for writing: Permission denied
```

(`truncate -s 0` would empty the file.) The protection works. Before you read on, think about this question: can one still *delete* this file?

```console setup="echo x > secret.txt; chmod 000 secret.txt"
$ rm -f secret.txt
$ ls secret.txt
ls: cannot access 'secret.txt': No such file or directory
```

It is gone. (`-f` only stops `rm` from asking first. It gives no additional rights.) One may not read a single character of the file, but one may destroy it.

This is not a mistake in Linux. It follows from what a file and what a folder really are there. After this chapter, you will find the result quite natural.

::: goals
- Read and set permissions, in letters and as an octal number
- Ask with `stat` for the size, kind and time of a file
- Explain the difference between a file and its name
- List a folder, and go through all folders below it
- Avoid the gap between checking and using
:::

## Who may do what? [Core]

Each file belongs to a user, its **owner**, and to a **group** of users. For three kinds of people, Linux stores what they may do: for the owner, for the group, and for all others. Only the first one that fits counts: for the owner, the rules of the group do not matter. And for each of them, there are three permissions: read (`r`), write (`w`) and execute (`x`).

That makes nine yes-or-no answers, so nine bits. `ls -l` shows them as letters at the beginning of each line, and `chmod` takes them as an octal number. One octal digit is exactly three bits, one for each letter:

```layers alt="The permissions 640 as letters, as bits and as octal digits. Owner: rw-, 110, 6. Group: r--, 100, 4. Others: ---, 000, 0."
**who** | owner | group | others
**letters** | `rw-` | `r--` | `---`
**bits** | 110 | 100 | 000
**digit** | 6 | 4 | 0
```

`r` counts 4, `w` counts 2, and `x` counts 1. The digit is their sum. These are the usual ones:

| Number | Letters | Meaning |
|---|---|---|
| 644 | `rw-r--r--` | a normal file: everybody reads, only the owner writes |
| 600 | `rw-------` | private, for example keys and passwords |
| 755 | `rwxr-xr-x` | a program, or a normal folder |
| 700 | `rwx------` | a private folder |

```console setup="umask 022; touch note.txt; mkdir box"
$ stat -c "%A %a %n" note.txt box
-rw-r--r-- 644 note.txt
drwxr-xr-x 755 box
$ chmod 600 note.txt
$ stat -c "%A %a %n" note.txt
-rw------- 600 note.txt
```

(`stat -c` prints exactly what you ask for: the letters, the number and the name.) The first letter is not a permission, but the kind: `-` for a file, `d` for a folder.

### For a folder, the letters mean something else

Imagine a folder as a list of names. Then the three permissions are easy to understand:

| Letter | for a file | for a folder |
|---|---|---|
| `r` | read the content | read the list of names |
| `w` | change the content | change the list: create, rename and **delete** names |
| `x` | start it as a program | go through it to the files inside |

Here is the solution of the riddle: whoever deletes a file changes the list in the *folder*, and not the file. So the permissions of the folder count: one needs `w` to change the list, and `x` to get into the folder at all. Our folder allows both. The file itself is not asked.

### New files: the umask

In [the chapter on system calls](15-01-system-calls-and-file-descriptors.md), you created files with `open(name, O_WRONLY | O_CREAT, 0644)`. The last number is a *wish*. The user can take away permissions from it in general, with the **umask**. The bits that are set in the umask are removed from the wish: `wish & ~mask`. In the program, `mode_t` is the type for permissions, a normal integer type. `O_EXCL` means: fail if the file already exists.

```c file=mask.c std=gnu17
#include <fcntl.h>
#include <stdio.h>
#include <sys/stat.h>
#include <unistd.h>

static void create(const char *name, mode_t wish)
{
    struct stat info;
    int fd = open(name, O_WRONLY | O_CREAT | O_EXCL, wish);

    if (fd == -1 || fstat(fd, &info) == -1) {
        perror(name);
        return;
    }
    printf("wish %03o, result %03o\n", (unsigned)wish, (unsigned)(info.st_mode & 0777));
    close(fd);
    unlink(name);                       /* delete it again */
}

int main(void)
{
    umask(022);
    create("mask.tmp", 0666);
    create("mask.tmp", 0600);
    umask(077);
    create("mask.tmp", 0666);
    return 0;
}
```

```output for=mask.c
wish 666, result 644
wish 600, result 600
wish 666, result 600
```

With the usual umask 022, the group and all others lose the permission to write. That is why programs normally ask for 0666: "as much as the user wants to allow". And they ask for 0600 if the content is nobody's business.

::: mistake 644 is not 0644
```c file=decimal.c std=gnu17 broken
#include <stdio.h>
#include <sys/stat.h>
#include <unistd.h>

int main(void)
{
    struct stat info;
    FILE *file = fopen("decimal.tmp", "w");

    if (file == NULL) {
        return 1;
    }
    fclose(file);
    chmod("decimal.tmp", 644);
    if (stat("decimal.tmp", &info) == 0) {
        printf("%03o\n", (unsigned)(info.st_mode & 0777));
    }
    unlink("decimal.tmp");
    return 0;
}
```

```output for=decimal.c
204
```

**What you see:** strange permissions. The owner may only write, but not read.

**Why:** in C, only the 0 at the front makes a number octal. 644 is a decimal number. In octal, it is 1204 (1 · 512 + 2 · 64 + 0 · 8 + 4). The last three digits are the permissions: 204.

**How to avoid it:** always write permissions as a 0 and three more digits, such as 0644.
:::

::: tip chmod does nothing?
If your folder is on a Windows drive (its path begins with `/mnt/c` or similar), Linux normally cannot store permissions there. `chmod` then reports no error, but nothing changes. Try the examples of this chapter in your Linux home folder: `cd ~`.
:::

## stat: everything except the content [Core]

What does the system know about a file without opening it? `stat` fills in a structure:

```c file=info.c std=gnu17 build-only
#include <stdio.h>
#include <sys/stat.h>
#include <time.h>

static const char *kind_of(mode_t mode)
{
    if (S_ISREG(mode)) {
        return "file";
    }
    if (S_ISDIR(mode)) {
        return "folder";
    }
    return "something else";
}

int main(int argc, char *argv[])
{
    for (int i = 1; i < argc; i++) {
        struct stat info;
        char when[40] = "";

        if (stat(argv[i], &info) == -1) {
            perror(argv[i]);
            continue;
        }
        strftime(when, sizeof when, "%Y-%m-%d %H:%M", localtime(&info.st_mtime));
        printf("%s: %s, %lld bytes, %03o, changed %s\n", argv[i], kind_of(info.st_mode),
               (long long)info.st_size, (unsigned)(info.st_mode & 0777), when);
    }
    return 0;
}
```

```console setup="umask 022; gcc -std=gnu17 info.c -o info; echo 'Buy milk' > note.txt; touch -d '2027-01-15 06:00' note.txt"
$ ./info note.txt missing.txt
note.txt: file, 9 bytes, 644, changed 2027-01-15 06:00
missing.txt: No such file or directory
```

The most important members of `struct stat`:

| Member | Contains |
|---|---|
| `st_mode` | the kind *and* the permissions, both in one number |
| `st_size` | the size in bytes |
| `st_mtime` | when the content was last changed, as `time_t` |
| `st_uid`, `st_gid` | the numbers of the owner and of the group |
| `st_ino` | the number of the file, which comes in a moment |
| `st_nlink` | how many names it has |

`st_mode` contains two things. For the kind, there are ready-made questions such as `S_ISDIR(mode)`. For the permissions, take the lowest nine bits: `mode & 0777`. For single ones, there are constants, for example `S_IRUSR` (read, user) or `S_IWOTH` (write, others).

There are three versions of the function:

- `stat(name, &info)` asks by the name.
- `fstat(fd, &info)` asks for a file that is already open.
- `lstat(name, &info)` does not follow a symbolic link, but describes the link itself.

`st_size` has the type `off_t`. There is no letter for it in `printf`, so one converts it to `long long`.

## A file is not its name [Core]

On Linux, a file has a number, the **inode number**. Behind this number, the system stores everything that `stat` shows, and where the content is. One thing is not there: the name.

The names are in the folders. A folder is a list of pairs: a name, and the number of the file. Such an entry is called a **link**. And nothing prevents two entries from having the same number:

```console setup="umask 022"
$ echo "Buy milk" > note.txt
$ ln note.txt todo.txt
$ echo "Buy bread" >> todo.txt
$ cat note.txt
Buy milk
Buy bread
$ stat -c "%n: %h" note.txt todo.txt
note.txt: 2
todo.txt: 2
$ rm note.txt
$ stat -c "%n: %h" todo.txt
todo.txt: 1
```

(`%h` is the number of names.) `ln` has not copied the file. It has given it a second name. Both are equal, and there is no "original" one. That is why the bread also appears in `note.txt`.

```memory-diagram title="Two names for one file"
# After ln: two entries with the same number
[folder]
note.txt | - | 812 -> file.inode 812
todo.txt | - | 812 -> file.inode 812
[file]
inode 812 | - | 19 bytes, 2 names
# After rm note.txt: one name is left, and the file stays
[folder]
todo.txt | - | 812 -> file.inode 812
[file]
inode 812 | - | 19 bytes, 1 name
```

::: mental-model Coat checks
In a theatre, the coats hang in a room behind the counter. Each has a number. You have a ticket with this number in your pocket. The file is the coat, the inode number is the number on the hook, and an entry in a folder is a ticket.

You can have a second ticket made for the same coat. If you tear up one ticket, the coat still hangs there. Only when the last ticket is gone does the coat leave the room.

**Where this breaks down:** when the last ticket is torn up, a coat would be gone at once. A file stays as long as a program still has it open. It has no name any more, but the program can go on reading and writing.
:::

That is why the function for deleting is called `unlink`. It removes *one name*. The file itself only disappears when two things are true: it has no name any more, and no program has it open.

This is often used for temporary files: create, open, and delete the name at once. The program goes on working with the descriptor, and nobody else finds the file. When the program ends, even by a crash, the system tidies up.

```c file=nameless.c std=gnu17
#include <fcntl.h>
#include <stdio.h>
#include <sys/stat.h>
#include <unistd.h>

int main(void)
{
    char text[20] = "";
    struct stat info;
    int fd = open("nameless.tmp", O_RDWR | O_CREAT | O_EXCL, 0600);

    if (fd == -1) {
        perror("nameless.tmp");
        return 1;
    }
    unlink("nameless.tmp");             /* the name is gone, the file is not */
    if (write(fd, "still here", 10) != 10 || lseek(fd, 0, SEEK_SET) == -1
        || read(fd, text, sizeof text - 1) == -1 || fstat(fd, &info) == -1) {
        perror("nameless.tmp");
        return 1;
    }
    printf("%s, with %d names\n", text, (int)info.st_nlink);
    close(fd);                          /* now it is gone */
    return 0;
}
```

```output for=nameless.c
still here, with 0 names
```

::: bug-story The disk is full, but there are no files
A server reports: the disk is full. The administrator finds a log file of 80 gigabytes, and deletes it. `ls` no longer shows it. But the disk is still full.

The program that writes the log has the file open. Only the name was deleted. The 80 gigabytes remain, and there are even more of them every hour. They can only be found with `lsof +L1`, which lists open files without a name. After a restart of the program, the space is suddenly free.

It would have been better to empty the file instead of deleting it: `truncate -s 0 server.log`.
:::

### Links with a name

The links above are called **hard links**. They only work on the same disk, and not for folders. The more frequent kind is the **symbolic link** (or *symlink*): `ln -s target name` creates the new entry `name`, which points to `target`. For example, after `ln -s note.txt today`, `cat today` shows the content of `note.txt`. A symbolic link is a small file of its own that contains nothing but a *path*, here `note.txt`. Whoever opens it is sent on to this path.

A symbolic link can point to folders and to other disks. But it does not hold anything: if the target is deleted, it points to nothing.

```quiz
Q: A file has two hard links, `a` and `b`. You delete `a`. What happens with `b`?
- [ ] It points to nothing now :: That would happen with a symbolic link.
- [ ] It is deleted as well :: Each name is deleted on its own.
- [x] Nothing, the content is still there :: Yes. Both names were equal, and one of them is left.
why: A file lives as long as it has a name, or somebody has it open.
```

## Reading a folder [Core]

A folder is a list, and one reads it entry by entry: `opendir`, then `readdir` again and again, and at the end `closedir`. It looks like reading a file with `fopen`. `DIR *` takes the place of `FILE *`. And each `readdir` delivers no bytes, but a pointer to a `struct dirent` (*directory entry*). Its member `d_name` contains the name.

```c file=list.c std=gnu17 build-only
#include <dirent.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

int main(int argc, char *argv[])
{
    const char *folder = argc > 1 ? argv[1] : ".";
    DIR *dir = opendir(folder);

    if (dir == NULL) {
        perror(folder);
        return 1;
    }

    struct dirent *entry = NULL;

    while (errno = 0, (entry = readdir(dir)) != NULL) {
        char path[4096];
        struct stat info;

        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
            continue;                   /* this folder, and the one above */
        }

        int length = snprintf(path, sizeof path, "%s/%s", folder, entry->d_name);

        if (length < 0 || (size_t)length >= sizeof path) {
            fprintf(stderr, "%s: name too long\n", entry->d_name);
        } else if (lstat(path, &info) == -1) {
            perror(path);
        } else {
            printf("%8lld %s%s\n", (long long)info.st_size, entry->d_name,
                   S_ISDIR(info.st_mode) ? "/" : "");
        }
    }
    if (errno != 0) {
        perror(folder);
    }
    closedir(dir);
    return 0;
}
```

```console setup="gcc -std=gnu17 list.c -o list; mkdir home; echo 'Buy milk' > home/note.txt; head -c 5000 /dev/zero > home/photo.jpg; mkdir home/music"
$ ./list home | grep -v music | sort -k 2
       9 note.txt
    5000 photo.jpg
$ ./list home | wc -l
3
```

Four things are important here:

1. **Every folder contains `.` and `..`**, itself and the folder above it. You nearly always want to skip them.
2. **The order is not laid down.** `readdir` delivers the entries as the file system has stored them. `ls` sorts them. (That is why the example pipes the output through `sort -k 2`, which sorts by the second word.)
3. **The end and an error look the same:** both times, `NULL`. So set `errno` to 0 before each call. If it is different from 0 after the loop, there was an error. In `while (errno = 0, ...)`, the comma executes the first part, and then uses the second one as the condition.
4. **`d_name` is only the name, without the folder.** That brings us to the most frequent mistake.

::: mistake The name without its folder
**What you see:** your program lists the current folder without problems. With any other folder, there is "No such file or directory" for each file. Or worse: wrong sizes.

**Why:** `stat(entry->d_name, ...)` searches in the *current* folder of your program, and not in the one you are reading. If there is a file with the same name, you get the data of this one.

**How to avoid it:** put the path together, as above with `snprintf`, and check the length.
:::

Other functions for folders and names:

| Function | What it does |
|---|---|
| `mkdir(name, 0755)` | creates a folder |
| `rmdir(name)` | deletes an *empty* folder |
| `rename(old, new)` | renames or moves, on the same disk. An existing file `new` is replaced in one step |
| `getcwd(buffer, size)` | the current folder |
| `chdir(name)` | changes the current folder of your program |

## Between checking and using [Core]

You want to create a file, but never overwrite an existing one. This looks right:

```c
if (stat(name, &info) == -1) {                          /* it does not exist */
    fd = open(name, O_WRONLY | O_CREAT | O_TRUNC, 0644);
}
```

But between the two lines, time passes. It is short, but another program may create the file in exactly this moment. Then you overwrite it. This is the same problem as with two threads and one variable, only that here, whole programs compete. It is called TOCTOU: *time of check to time of use*.

An attacker can even bring this moment about. If your program runs with more permissions than the attacker, the attacker puts a symbolic link there in the gap, for example to the file with the passwords.

The solution is always the same: do not ask first. Do it, and look at the result. And let the kernel do checking and acting in *one* step:

```c
fd = open(name, O_WRONLY | O_CREAT | O_EXCL, 0644);
if (fd == -1 && errno == EEXIST) {
    /* it already exists */
}
```

| In place of | Take |
|---|---|
| "does it exist?", then create | `O_CREAT \| O_EXCL` |
| "may I read it?" (with the function `access`), then open | simply `open`, and look at `errno` |
| `stat(name)`, then `open(name)` | `open(name)`, then `fstat(fd)` |
| thinking up a name for a temporary file | `mkstemp`: finds a free name, and creates the file at once |

::: in-firmware Files without users
On an SD card in a device, there is usually the file system FAT, and in the flash memory often *littlefs*. Both know folders, sizes and names. But owners and permissions do not exist there, because there is only one program. The functions look very similar to the ones here: in the library FatFs, `f_stat`, `f_opendir`, `f_readdir`. Hard links do not exist in FAT, because there, the size and the place of the content are stored directly beside the name.
:::

::: wondering Why does a program need the permission `x`?
Because Linux does not recognise programs by their name. On Windows, `.exe` says that a file is a program. On Linux, a bit says so. The compiler sets it for its result, and that is why you never noticed it. But if you download a program or write a script, you need `chmod +x name`. This adds the `x`, and leaves everything else as it is.
:::

## Going down through all folders [Deeper]

How large is a folder with everything in it? For each folder inside, the same question comes up again. So this is a tree, and you know the solution from [Trees](14-08-trees.md): recursion.

```c file=total.c std=gnu17 build-only
#include <dirent.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

/* All bytes in the files below this path. */
static long long total(const char *path)
{
    struct stat info;

    if (lstat(path, &info) == -1) {
        perror(path);
        return 0;
    }
    if (!S_ISDIR(info.st_mode)) {
        return S_ISREG(info.st_mode) ? info.st_size : 0;
    }

    DIR *dir = opendir(path);

    if (dir == NULL) {
        perror(path);
        return 0;
    }

    long long sum = 0;

    for (struct dirent *e = readdir(dir); e != NULL; e = readdir(dir)) {
        char inside[4096];

        if (strcmp(e->d_name, ".") == 0 || strcmp(e->d_name, "..") == 0) {
            continue;
        }
        if (snprintf(inside, sizeof inside, "%s/%s", path, e->d_name) < (int)sizeof inside) {
            sum += total(inside);
        }
    }
    closedir(dir);
    return sum;
}

int main(int argc, char *argv[])
{
    const char *path = argc > 1 ? argv[1] : ".";

    printf("%lld bytes in %s\n", total(path), path);
    return 0;
}
```

```console setup="gcc -std=gnu17 total.c -o total; mkdir -p home/music/old; head -c 100 /dev/zero > home/a; head -c 2000 /dev/zero > home/music/b; head -c 30000 /dev/zero > home/music/old/c; ln -s .. home/music/up"
$ find home -type f -size +0 | sort
home/a
home/music/b
home/music/old/c
$ ./total home
32100 bytes in home
```

Two things deserve attention:

- **`.` and `..` must be skipped.** Otherwise, the recursion never ends.
- **`lstat`, and not `stat`.** In `home/music`, there is also a symbolic link `up`, which points to the folder above. With `stat`, the program would follow it, come back to `home`, find `music` again, then `up` again, and so on for ever. With such links, the tree has become a [graph](14-12-graphs.md) with a circle.

Each level keeps a folder open, and 4096 bytes on the stack. For very deep trees, there is `nftw` in `<ftw.h>`: it goes through everything, and calls your function for each entry.

## More bits, and safer paths [Expert]

- **There are three more bits above the nine.** *setuid* (04000): the program runs with the permissions of its owner, and not with those of the user who starts it. In this way, `passwd` may change the file with the passwords. Every such program is a popular target. *setgid* (02000) is the same for the group. The *sticky bit* (01000) for a folder is the exception to the rule from the beginning: here, only the owner of a file (or of the folder) may delete it, although others may write into the folder, too. This is why nobody can delete your files in `/tmp`, although everybody may write there. In `ls -l`, you see it as a `t` at the end.
- **root is not asked.** For the administrator (user number 0), reading and writing are always allowed. So test permissions as a normal user, otherwise everything seems to work.
- **`openat(dirfd, name, flags)`** opens relative to a folder that is already open. So nobody can exchange a folder in the middle of the path while you are working in it. `fopen` uses it as well, as you have seen with `strace`. In the same way, there are `fstatat`, `unlinkat` and `renameat`.
- **`d_type`** in `struct dirent` often already says whether an entry is a folder, without a `stat` for each one. But some file systems only deliver `DT_UNKNOWN`. Then you have to ask after all.
- **Durable renaming:** for a safe replacement ([Binary files and positions](09-18-binary-files-and-positions.md)), one writes a new file, calls `fsync`, and then `rename`. Strictly speaking, one more step belongs to it: open the *folder*, and call `fsync` for it, too. Because the name is there, and not in the file.
- **Names are bytes.** Only `/` and the 0 are forbidden. A name can contain line breaks, or be invalid UTF-8. A program that expects one name per line can be deceived with this.

## Exercises [Core]

::: exercise 1 What remains?
Which three lines does this program print? Calculate with octal numbers: the bits of the umask are taken away.

```c file=ex1.c std=gnu17
#include <fcntl.h>
#include <stdio.h>
#include <sys/stat.h>
#include <unistd.h>

static void show(mode_t mask, mode_t wish)
{
    struct stat info;

    umask(mask);

    int fd = open("ex1.tmp", O_WRONLY | O_CREAT | O_EXCL, wish);

    if (fd == -1 || fstat(fd, &info) == -1) {
        perror("ex1.tmp");
        return;
    }
    printf("%03o\n", (unsigned)(info.st_mode & 0777));
    close(fd);
    unlink("ex1.tmp");
}

int main(void)
{
    show(022, 0777);
    show(027, 0666);
    show(002, 0644);
    return 0;
}
```

Then write down the three results in letters. (The first one is `rwxr-xr-x`.)

::: hint
It is not a subtraction. 6 is `110`, and 7 is `111`. Taking away all three bits from `110` gives `000`.
:::

::: solution
```output for=ex1.c
755
640
644
```

- 0777 without 022: `rwxr-xr-x`.
- 0666 without 027: `rw-r-----`. The others lose everything. A subtraction would have given 637, which is wrong.
- 0644 without 002: `rw-r--r--`. The others did not have the permission to write anyway, so nothing changes.

The formula `wish & ~mask` does exactly this.
:::
:::

::: exercise 2 From bits to letters
Complete `letters`. It turns the lowest nine bits of a mode into nine letters.

```c file=ex2-start.c std=gnu17 starter
#include <stdio.h>
#include <sys/stat.h>

static void letters(mode_t mode, char text[10])
{
    /* TODO */
    (void)mode;
    text[0] = '\0';
}

int main(void)
{
    char text[10];
    const mode_t tests[] = {0644, 0755, 0600, 0421, 0};

    for (int i = 0; i < 5; i++) {
        letters(tests[i], text);
        printf("%03o %s\n", (unsigned)tests[i], text);
    }
    return 0;
}
```

::: hint
Go through the nine places from left to right. The first one belongs to the bit with the value 0400, so `1 << 8`. The letters repeat after three places.
:::

::: solution
```c file=ex2.c std=gnu17
#include <stdio.h>
#include <sys/stat.h>

static void letters(mode_t mode, char text[10])
{
    const char *all = "rwxrwxrwx";

    for (int i = 0; i < 9; i++) {
        text[i] = (mode >> (8 - i)) & 1 ? all[i] : '-';
    }
    text[9] = '\0';
}

int main(void)
{
    char text[10];
    const mode_t tests[] = {0644, 0755, 0600, 0421, 0};

    for (int i = 0; i < 5; i++) {
        letters(tests[i], text);
        printf("%03o %s\n", (unsigned)tests[i], text);
    }
    return 0;
}
```

```output for=ex2.c
644 rw-r--r--
755 rwxr-xr-x
600 rw-------
421 r---w---x
000 ---------
```
:::
:::

::: exercise 3 Nothing found
This program creates a folder with two files, lists them with their sizes, and deletes everything again. The listing goes wrong. Repair it, and sort the names, so that the output is always the same.

```c file=ex3-start.c std=gnu17 starter
#include <dirent.h>
#include <stdio.h>
#include <sys/stat.h>
#include <unistd.h>

static void create(const char *name, const char *text)
{
    FILE *file = fopen(name, "w");

    if (file != NULL) {
        fputs(text, file);
        fclose(file);
    }
}

static void list(const char *folder)
{
    DIR *dir = opendir(folder);

    if (dir == NULL) {
        perror(folder);
        return;
    }
    for (struct dirent *e = readdir(dir); e != NULL; e = readdir(dir)) {
        struct stat info;

        if (stat(e->d_name, &info) == -1) {
            printf("%s: not found\n", e->d_name);
        } else {
            printf("%s: %lld\n", e->d_name, (long long)info.st_size);
        }
    }
    closedir(dir);
}

int main(void)
{
    mkdir("ex3-box", 0755);
    create("ex3-box/pear", "green");
    create("ex3-box/apple", "red");
    list("ex3-box");
    unlink("ex3-box/pear");
    unlink("ex3-box/apple");
    rmdir("ex3-box");
    return 0;
}
```

The right output is `apple: 3` and `pear: 5`, each in a line of its own. There are at most 100 entries.

::: hint
Two mistakes in the listing: the path is missing, and two special entries do not belong in the list. The sorting is new.
:::

::: hint
First collect the names in an array, `static char names[100][256]`, then `qsort`, and only then ask for the sizes.
:::

::: solution
```c file=ex3.c std=gnu17
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

enum { MOST = 100, NAME = 256 };

static void create(const char *name, const char *text)
{
    FILE *file = fopen(name, "w");

    if (file != NULL) {
        fputs(text, file);
        fclose(file);
    }
}

static int compare(const void *a, const void *b)
{
    return strcmp(a, b);
}

static void list(const char *folder)
{
    static char names[MOST][NAME];
    size_t count = 0;
    DIR *dir = opendir(folder);

    if (dir == NULL) {
        perror(folder);
        return;
    }
    for (struct dirent *e = readdir(dir); e != NULL && count < MOST; e = readdir(dir)) {
        if (strcmp(e->d_name, ".") != 0 && strcmp(e->d_name, "..") != 0) {
            snprintf(names[count], NAME, "%s", e->d_name);
            count++;
        }
    }
    closedir(dir);
    qsort(names, count, NAME, compare);
    for (size_t i = 0; i < count; i++) {
        char path[1024];
        struct stat info;

        snprintf(path, sizeof path, "%s/%.255s", folder, names[i]);
        if (stat(path, &info) == -1) {
            printf("%s: not found\n", names[i]);
        } else {
            printf("%s: %lld\n", names[i], (long long)info.st_size);
        }
    }
}

int main(void)
{
    mkdir("ex3-box", 0755);
    create("ex3-box/pear", "green");
    create("ex3-box/apple", "red");
    list("ex3-box");
    unlink("ex3-box/pear");
    unlink("ex3-box/apple");
    rmdir("ex3-box");
    return 0;
}
```

```output for=ex3.c
apple: 3
pear: 5
```

Each element of the array is itself an array of 256 characters. So `qsort` gets the size 256, and `compare` can hand both addresses directly to `strcmp`.
:::
:::

::: exercise 4 What is it?
Write `ex4.c`. For each argument, it prints one line, `NAME: KIND`. KIND is `file (N bytes)`, `folder`, `symbolic link`, `device`, or `something else`. If `lstat` fails for it, `NAME: ` and the reason from `strerror`, also on standard output. It returns 1 if this happened at least once. Without arguments, `Usage: ex4 NAME...` on stderr and 2.

`/dev/null` is a device. The system calls it a *character device*, and the question is `S_ISCHR(mode)`. There is also `S_ISBLK(mode)`, for disks. Symbolic links should not be followed: `S_ISLNK(mode)`.

::: hint
Which of the three functions `stat`, `fstat` and `lstat` do you need here?
:::

::: solution
```c file=ex4.c std=gnu17 args="/ /dev/null missing.txt" exit=1
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

static void print_kind(const struct stat *info)
{
    if (S_ISREG(info->st_mode)) {
        printf("file (%lld bytes)\n", (long long)info->st_size);
    } else if (S_ISDIR(info->st_mode)) {
        printf("folder\n");
    } else if (S_ISLNK(info->st_mode)) {
        printf("symbolic link\n");
    } else if (S_ISCHR(info->st_mode) || S_ISBLK(info->st_mode)) {
        printf("device\n");
    } else {
        printf("something else\n");
    }
}

int main(int argc, char *argv[])
{
    int result = 0;

    if (argc < 2) {
        fprintf(stderr, "Usage: ex4 NAME...\n");
        return 2;
    }
    for (int i = 1; i < argc; i++) {
        struct stat info;

        printf("%s: ", argv[i]);
        if (lstat(argv[i], &info) == -1) {
            printf("%s\n", strerror(errno));
            result = 1;
        } else {
            print_kind(&info);
        }
    }
    return result;
}
```

```output for=ex4.c
/: folder
/dev/null: device
missing.txt: No such file or directory
```

```output for=ex4.c args="/proc/self /etc/passwd/x" exit=1
/proc/self: symbolic link
/etc/passwd/x: Not a directory
```

```output for=ex4.c args="" exit=2
Usage: ex4 NAME...
```

`/etc/passwd` is a file. So nothing can be inside it, and the system says "Not a directory". `/proc/self` is a symbolic link that always points to the folder of the program that asks.

One detail: `printf` stands between `argv[i]` and `lstat`. Is `errno` in danger? No, because `lstat` comes afterwards, and its `errno` is used at once.
:::
:::

::: challenge 5 The largest files
Write `ex5.c`. `./ex5 FOLDER` goes through the folder and everything below it, and prints the five largest files, the largest one first, as `SIZE PATH`. With equal sizes, in alphabetical order of the paths. Symbolic links are neither followed nor counted. Folders that cannot be read are reported on stderr, and skipped. If the folder itself does not exist, `ex5: NAME: REASON` on stderr and 1. Wrong use: `Usage: ex5 FOLDER` on stderr and 2.

For a test, make a small folder:

```
mkdir -p box/deep/er
head -c 500 /dev/zero > box/a
head -c 9000 /dev/zero > box/deep/b
head -c 500 /dev/zero > box/deep/er/c
```

You do not need to store all files. Think of [Searching](14-10-searching.md) and of the heap: for only five, a small sorted array is enough.

::: hint
Write a function `offer(size, path)`: it puts the file into the array of the best five, if it belongs there, and drops the last one.
:::

::: solution
```c file=ex5.c std=gnu17 args="no-such-folder" exit=1
#include <dirent.h>
#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

enum { BEST = 5, PATH = 4096 };

struct file {
    long long size;
    char path[PATH];
};

struct ranking {
    struct file files[BEST];        /* the largest one first */
    int count;
};

static bool before(long long size, const char *path, const struct file *other)
{
    return size != other->size ? size > other->size : strcmp(path, other->path) < 0;
}

/* Puts the file into its place, if it belongs to the best ones. */
static void offer(struct ranking *r, long long size, const char *path)
{
    int place = r->count;

    while (place > 0 && before(size, path, &r->files[place - 1])) {
        place--;
    }
    if (place == BEST) {
        return;
    }
    if (r->count < BEST) {
        r->count++;
    }
    for (int i = r->count - 1; i > place; i--) {
        r->files[i] = r->files[i - 1];
    }
    r->files[place].size = size;
    snprintf(r->files[place].path, PATH, "%s", path);
}

/* false with errno set if the folder cannot be opened. */
static bool search(struct ranking *r, const char *folder)
{
    DIR *dir = opendir(folder);

    if (dir == NULL) {
        return false;
    }
    for (struct dirent *e = readdir(dir); e != NULL; e = readdir(dir)) {
        char path[PATH];
        struct stat info;

        if (strcmp(e->d_name, ".") == 0 || strcmp(e->d_name, "..") == 0) {
            continue;
        }
        if (snprintf(path, sizeof path, "%s/%s", folder, e->d_name) >= PATH) {
            continue;                           /* too long */
        }
        if (lstat(path, &info) == -1) {
            fprintf(stderr, "ex5: %s: %s\n", path, strerror(errno));
        } else if (S_ISREG(info.st_mode)) {
            offer(r, (long long)info.st_size, path);
        } else if (S_ISDIR(info.st_mode) && !search(r, path)) {
            fprintf(stderr, "ex5: %s: %s\n", path, strerror(errno));
        }
    }
    closedir(dir);
    return true;
}

int main(int argc, char *argv[])
{
    static struct ranking r;

    if (argc != 2) {
        fprintf(stderr, "Usage: ex5 FOLDER\n");
        return 2;
    }
    if (!search(&r, argv[1])) {
        fprintf(stderr, "ex5: %s: %s\n", argv[1], strerror(errno));
        return 1;
    }
    for (int i = 0; i < r.count; i++) {
        printf("%lld %s\n", r.files[i].size, r.files[i].path);
    }
    return 0;
}
```

```output for=ex5.c
ex5: no-such-folder: No such file or directory
```

```output for=ex5.c args="" exit=2
Usage: ex5 FOLDER
```

With the folder from the task, and a few more files:

```console setup="gcc -std=gnu17 ex5.c -o ex5; mkdir -p box/deep/er; head -c 500 /dev/zero > box/a; head -c 9000 /dev/zero > box/deep/b; head -c 500 /dev/zero > box/deep/er/c; ln -s .. box/deep/up; mkdir box/locked; chmod 000 box/locked"
$ ./ex5 box
ex5: box/locked: Permission denied
9000 box/deep/b
500 box/a
500 box/deep/er/c
$ for i in 1 2 3 4 5 6; do head -c ${i}00 /dev/zero > box/file$i; done
$ ./ex5 box 2> /dev/null
9000 box/deep/b
600 box/file6
500 box/a
500 box/deep/er/c
500 box/file5
```
:::
:::

## Quiz [Core]

```quiz
Q: What does 0640 mean?
- [ ] everybody may read :: The last digit is 0, so the others may do nothing.
- [x] the owner reads and writes, the group reads :: Yes. 6 is 4 + 2, and 4 is only reading.
- [ ] the owner may execute it :: This would need the 1, for example 7.
why: Three digits: owner, group, others. 4 read, 2 write, 1 execute.

Q: Which permission do you need to delete the file `box/a`?
- [ ] `w` for the file `a` :: It is not asked.
- [ ] `r` for the file and `x` for the folder :: Nobody has to read the content.
- [x] `w` and `x` for the folder `box` :: Yes. An entry in its list is removed.
why: The name is in the folder, and not in the file.

Q: `stat(entry->d_name, &info)` always fails, although `readdir` has just delivered the name. Why?
- [x] The folder is missing in the path :: Yes. The name is searched for in the current folder.
- [ ] The file is still open :: `stat` does not care.
- [ ] `readdir` delivers deleted files :: Only names that are really there.
why: `d_name` is a name, and not a path.

Q: Why is `open` with `O_CREAT | O_EXCL` better than `stat` first and then `open`?
- [ ] It is shorter :: That, too, but it is not the point.
- [x] Checking and creating are one step :: Yes. No other program can come in between.
- [ ] `stat` does not work with new files :: It says correctly that they do not exist.
why: A gap between checking and using can always be hit, by chance or on purpose.

Q: A program deletes a file that another program has open. What happens to the other one?
- [ ] Its next `read` reports an error :: It notices nothing.
- [ ] Deleting is refused :: This is so on Windows, in most cases.
- [x] It goes on working with the file as before :: Yes. Only the name is gone. The file disappears when it is closed.
why: `unlink` removes a name, and not the file.
```

::: summary
- Nine bits say who may read, write and execute: owner, group, others. In C, write them in octal, with a 0 at the front.
- For folders, `w` means changing the list of names. So deleting depends on the folder.
- `stat` tells you the kind, size, time and permissions of a file. `S_ISDIR(mode)` asks for the kind.
- A file is a number with content. Names are entries in folders. `unlink` removes a name.
- `readdir` delivers names in any order, also `.` and `..`. Put the folder in front of the name.
- Do not check first and act afterwards. Act, and look at the error.

| Task | Code |
|---|---|
| ask for the size | `stat(name, &info)`, then `info.st_size` |
| is it a folder? | `S_ISDIR(info.st_mode)` |
| only the permissions | `info.st_mode & 0777` |
| go through a folder | `opendir`, `readdir` until `NULL`, `closedir` |
| create only if new | `open(name, O_WRONLY \| O_CREAT \| O_EXCL, 0644)` |
| delete | `unlink(name)`, for folders `rmdir(name)` |
:::

So far, there was always only one program: yours. But the terminal in which you type `./ex5` is a program, too. How does it start yours? And what happens if a program starts itself a second time? You will find out in [Processes](15-04-processes.md).
