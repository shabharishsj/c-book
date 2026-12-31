# Library reference

The functions of the standard library that you need most often, sorted by header. Each one with its prototype in short form, and what one easily forgets. The complete description is in `man 3 name`, and at `cppreference.com`. A map of all headers is in [Map of the library](10-01-map-of-the-library.md).

## stdio.h: input and output [Core]

| Function | What it does | Remember |
|---|---|---|
| `FILE *fopen(name, mode)` | opens a file: `"r"`, `"w"`, `"a"`, with `b` for binary, `+` for both directions | `NULL` if it fails. `"w"` empties the file |
| `int fclose(file)` | writes what is left, and closes | when writing, check: 0 means success |
| `int printf(format, ...)` | prints to `stdout` | see [printf and scanf formats](90-03-printf-and-scanf-formats.md) |
| `int fprintf(file, format, ...)` | prints to a file, for example `stderr` | |
| `int snprintf(buffer, size, format, ...)` | prints into an array | returns the length that it *would* need |
| `char *fgets(buffer, size, file)` | reads a line, at most size - 1 characters | keeps the `'\n'`. If it is missing, the line was too long, or it was the last one. `NULL` at the end |
| `int fputs(text, file)` | writes a text, without a new line | |
| `int fgetc(file)`, `int getchar(void)` | one character | store it in an `int`, because of `EOF` |
| `int fputc(c, file)`, `int putchar(c)` | writes a character | |
| `int ungetc(c, file)` | puts one character back | only one is guaranteed |
| `int scanf(format, ...)` | reads from `stdin` | for people, `fgets` is better. See [Safe input](06-13-safe-input.md) |
| `int puts(text)` | writes a text and a new line to `stdout` | |
| `int sscanf(text, format, ...)` | takes a text apart | compare the result with the number of values |
| `size_t fread(p, size, count, file)` | reads binary data | returns the number of *elements* |
| `size_t fwrite(p, size, count, file)` | writes binary data | the same |
| `int fseek(file, offset, from)` | goes to a place: `SEEK_SET`, `SEEK_CUR`, `SEEK_END` | `long ftell(file)` says where you are |
| `int fflush(file)` | sends the buffer off | only for output |
| `int feof(file)`, `int ferror(file)` | why did reading end? | ask only *after* a failure |
| `int remove(name)`, `int rename(old, new)` | delete, rename | 0 means success |
| `void perror(text)` | prints text and the reason from `errno` | on `stderr` |

## stdlib.h: memory, numbers, order [Core]

| Function | What it does | Remember |
|---|---|---|
| `void *malloc(size)` | memory, not set | `NULL` if there is none |
| `void *calloc(count, size)` | memory, all zero | checks the multiplication |
| `void *realloc(p, size)` | larger or smaller | `NULL`: the old block is still there |
| `void free(p)` | gives it back | `free(NULL)` is allowed |
| `long strtol(text, &end, base)` | text to number | `errno = 0` before, then check `end` and `errno` |
| `double strtod(text, &end)` | text to a number with a fraction | the same |
| `int abs(n)`, `long labs(n)` | absolute value | undefined for the smallest number |
| `void qsort(array, count, size, compare)` | sorts | `int compare(const void *a, const void *b)` gets two addresses of elements, and returns < 0, 0 or > 0 |
| `void *bsearch(key, array, count, size, compare)` | searches in a sorted array | the same `compare`. `NULL` if not found |
| `int rand(void)`, `void srand(seed)` | simple random numbers | not for secrets |
| `void exit(status)` | ends the program properly | `EXIT_SUCCESS`, `EXIT_FAILURE` |
| `void abort(void)` | ends it at once, with a core dump | |
| `int atexit(function)` | will be called at the end | |
| `char *getenv(name)` | an environment variable | `NULL` if there is none |
| `int system(command)` | runs a command | never with text from outside |

## string.h: text and memory [Core]

| Function | What it does | Remember |
|---|---|---|
| `size_t strlen(s)` | length without the `'\0'` | walks through the whole text |
| `int strcmp(a, b)`, `strncmp(a, b, n)` | compares | 0 means *equal* |
| `char *strcpy(to, from)` | copies | you must know that there is room |
| `char *strcat(to, from)` | appends | the same, and it walks to the end each time |
| `char *strncpy(to, from, n)` | fills exactly n bytes | may leave out the `'\0'`. Better `snprintf` |
| `char *strchr(s, c)`, `strrchr(s, c)` | first or last place of a character | `NULL` if there is none |
| `char *strstr(s, part)` | first place of a text | `NULL` if there is none |
| `size_t strspn(s, set)`, `strcspn(s, set)` | how many characters at the beginning are (not) in the set | `line[strcspn(line, "\n")] = '\0';` |
| `char *strpbrk(s, set)` | first character that is in the set | |
| `char *strtok(s, set)` | cuts a text into words | first call with the text, all others with `NULL`. Changes the text, and works on one text at a time |
| `char *strerror(number)` | text for an error number | |
| `void *memcpy(to, from, n)` | copies bytes | the areas must not overlap |
| `void *memmove(to, from, n)` | copies bytes | may overlap |
| `void *memset(p, value, n)` | fills bytes | only sensible for 0 and for characters |
| `int memcmp(a, b, n)` | compares bytes | not for structures, because of the gaps |
| `void *memchr(p, value, n)` | looks for a byte | |

`strdup` and `strndup` (copy into new memory) belong to POSIX, and to C since C23.

## ctype.h: characters [Core]

`isalpha`, `isdigit`, `isalnum`, `isspace`, `isblank`, `isupper`, `islower`, `ispunct`, `isprint`, `isgraph`, `iscntrl`, `isxdigit`: each returns "not 0" for yes. `toupper` and `tolower` convert.

Always with a cast: `isalpha((unsigned char)c)`. Without it, a negative `char` is undefined. See [Testing characters and text](10-02-testing-characters-and-text.md).

## math.h: calculate [Core]

Link with `-lm`. The functions take and return `double`. With `f` at the end (`sqrtf`), they do so with `float`. `lround` returns a `long`. The last row contains macros for every floating type.

| Function | What it does |
|---|---|
| `sqrt(x)`, `cbrt(x)`, `hypot(x, y)` | square root, cube root, √(x² + y²) |
| `pow(x, y)`, `exp(x)`, `log(x)`, `log10(x)`, `log2(x)` | power, e to the x, logarithms |
| `sin(x)`, `cos(x)`, `tan(x)`, `atan2(y, x)` | angles in radians |
| `floor(x)`, `ceil(x)`, `trunc(x)`, `round(x)` | down, up, towards 0, to the nearest |
| `lround(x)` | rounded, as a `long` |
| `fabs(x)`, `fmod(x, y)`, `fmin(x, y)`, `fmax(x, y)` | absolute value, remainder, smaller, larger |
| `isnan(x)`, `isinf(x)`, `isfinite(x)` | special values |

## The small headers [Core]

| Header | Contains |
|---|---|
| `<assert.h>` | `assert(condition)`, `static_assert` |
| `<errno.h>` | `errno`, `ERANGE`, `ENOENT` and others |
| `<limits.h>` | `INT_MAX`, `INT_MIN`, `UINT_MAX`, `LONG_MAX`, `CHAR_BIT` |
| `<float.h>` | `DBL_EPSILON`, `DBL_MAX`, `DBL_DIG` |
| `<stdbool.h>` | `bool`, `true`, `false` (keywords since C23) |
| `<stddef.h>` | `size_t`, `NULL`, `ptrdiff_t`, `offsetof` |
| `<stdint.h>` | `uint8_t` to `uint64_t`, `int8_t` to `int64_t`, `UINT32_MAX`, `uintptr_t` |
| `<inttypes.h>` | `PRIu32`, `SCNu32` and others |
| `<stdarg.h>` | `va_list`, `va_start`, `va_arg`, `va_end`, `va_copy` |
| `<time.h>` | `time`, `clock`, `localtime`, `gmtime`, `mktime`, `strftime`, `difftime`, `timespec_get` |
| `<signal.h>` | `signal`, `raise`, `sig_atomic_t`, `SIGINT` |
| `<setjmp.h>` | `setjmp`, `longjmp` |
| `<locale.h>` | `setlocale` |
| `<stdatomic.h>`, `<threads.h>` | atomic types, threads (both may be missing) |
| `<stdnoreturn.h>`, `<stdalign.h>` | `noreturn`, `alignas`, `alignof` |

This program uses the address of each function from the tables above. If one of the names were wrong, it could not be built. (Only the macros are missing: they have no address.)

```c file=names.c flags="-lm" drop="-Wpedantic"
#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

typedef void (*any)(void);

int main(void)
{
    const any functions[] = {
        (any)fopen, (any)fclose, (any)printf, (any)fprintf, (any)snprintf, (any)fgets,
        (any)fputs, (any)puts, (any)fgetc, (any)getchar, (any)fputc, (any)putchar, (any)ungetc,
        (any)scanf, (any)sscanf, (any)fread, (any)fwrite, (any)fseek, (any)ftell, (any)fflush, (any)feof,
        (any)ferror, (any)remove, (any)rename, (any)perror,
        (any)malloc, (any)calloc, (any)realloc, (any)free, (any)strtol, (any)strtod, (any)abs,
        (any)labs, (any)qsort, (any)bsearch, (any)rand, (any)srand, (any)exit, (any)abort,
        (any)atexit, (any)getenv, (any)system,
        (any)strlen, (any)strcmp, (any)strncmp, (any)strcpy, (any)strcat, (any)strncpy,
        (any)strchr, (any)strrchr, (any)strstr, (any)strspn, (any)strcspn, (any)strpbrk,
        (any)strtok, (any)strerror, (any)memcpy, (any)memmove, (any)memset, (any)memcmp,
        (any)memchr,
        (any)isalpha, (any)isdigit, (any)isalnum, (any)isspace, (any)isblank, (any)isupper,
        (any)islower, (any)ispunct, (any)isprint, (any)isgraph, (any)iscntrl, (any)isxdigit,
        (any)toupper, (any)tolower,
        (any)sqrt, (any)cbrt, (any)hypot, (any)pow, (any)exp, (any)log, (any)log10, (any)log2,
        (any)sin, (any)cos, (any)tan, (any)atan2, (any)floor, (any)ceil, (any)trunc,
        (any)round, (any)lround, (any)fabs, (any)fmod, (any)fmin, (any)fmax,
        (any)time, (any)clock, (any)localtime, (any)gmtime, (any)mktime, (any)strftime,
        (any)difftime, (any)timespec_get,
    };
    size_t found = 0;

    for (size_t i = 0; i < sizeof functions / sizeof functions[0]; i++) {
        found += functions[i] != NULL;
    }
    printf("%zu functions found\n", found);
    return 0;
}
```

```output for=names.c
104 functions found
```

## Beyond C: the most frequent POSIX functions [Deeper]

Only on Unix systems, with `-std=gnu17`. More about them in Part 15, beginning with [System calls and file descriptors](15-01-system-calls-and-file-descriptors.md).

| Header | Functions |
|---|---|
| `<unistd.h>` | `read`, `write`, `close`, `fork`, `execvp`, `pipe`, `dup2`, `sleep`, `getpid`, `unlink`, `getopt` |
| `<fcntl.h>` | `open` with `O_RDONLY`, `O_CREAT` and others |
| `<sys/stat.h>` | `stat`, `mkdir`, `chmod` |
| `<sys/wait.h>` | `waitpid`, `WIFEXITED`, `WEXITSTATUS` |
| `<signal.h>` | `sigaction`, `kill` |
| `<pthread.h>` | `pthread_create`, `pthread_join`, `pthread_mutex_lock`. Build with `-pthread` |
| `<poll.h>` | `poll` |
| `<sys/socket.h>`, `<netdb.h>` | `socket`, `connect`, `bind`, `listen`, `accept`, `getaddrinfo` |
| `<sys/mman.h>` | `mmap`, `munmap` |
| `<time.h>` | `clock_gettime`, `nanosleep` |
