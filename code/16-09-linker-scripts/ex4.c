#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

enum { LARGEST = 1000000, LINE = 300 };

/* A whole number from 1 to LARGEST, or 0. */
static long parse(const char *text)
{
    char *end = NULL;
    long n = strtol(text, &end, 10);

    return end != text && *end == '\0' && n >= 1 && n <= LARGEST ? n : 0;
}

/* Rounded up. */
static long percent(long used, long all)
{
    return (used * 100 + all - 1) / all;
}

int main(int argc, char *argv[])
{
    long flash = argc == 4 ? parse(argv[1]) * 1024 : 0;
    long ram = argc == 4 ? parse(argv[2]) * 1024 : 0;
    long stack = argc == 4 ? parse(argv[3]) : 0;
    char line[LINE];
    bool all_ok = true;

    if (flash == 0 || ram == 0 || stack == 0) {
        fprintf(stderr, "Usage: ex4 FLASH_KB RAM_KB STACK\n");
        return 2;
    }
    while (fgets(line, sizeof line, stdin) != NULL) {
        char name[100];
        long text = 0;
        long data = 0;
        long bss = 0;

        if (sscanf(line, "%ld %ld %ld %*d %*x %99s", &text, &data, &bss, name) != 4) {
            continue;
        }

        long in_flash = text + data;
        long in_ram = data + bss;
        const char *verdict = "ok";

        if (in_flash > flash) {
            verdict = "flash full";
        } else if (in_ram + stack > ram) {
            verdict = "stack too small";
        }
        printf("%s: flash %ld%%, ram %ld%%, %s\n", name, percent(in_flash, flash),
               percent(in_ram, ram), verdict);
        all_ok = all_ok && verdict[0] == 'o';
    }
    return all_ok ? 0 : 1;
}
