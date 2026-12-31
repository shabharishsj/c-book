#include <errno.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#define FLASH_SIZE  (128u * 1024)
#define RAM_BEGIN   0x20000000u
#define RAM_SIZE    (20u * 1024)
#define ERASED      0xFFFFFFFFu

static bool parse(const char *text, uint32_t *value)
{
    char *end = NULL;

    errno = 0;

    unsigned long n = strtoul(text, &end, 16);

    if (end == text || *end != '\0' || text[0] == '-' || errno != 0 || n > UINT32_MAX) {
        return false;
    }
    *value = (uint32_t)n;
    return true;
}

/* NULL if everything is fine. */
static const char *what_is_wrong(uint32_t stack, uint32_t reset)
{
    if (stack == ERASED && reset == ERASED) {
        return "empty flash";
    }
    if (stack <= RAM_BEGIN || stack > RAM_BEGIN + RAM_SIZE) {
        return "stack not in ram";
    }
    if (stack % 8 != 0) {
        return "stack not aligned";
    }
    if (reset >= FLASH_SIZE) {
        return "reset not in flash";
    }
    if ((reset & 1u) == 0) {
        return "not thumb";
    }
    return NULL;
}

int main(int argc, char *argv[])
{
    uint32_t stack = 0;
    uint32_t reset = 0;

    if (argc != 3 || !parse(argv[1], &stack) || !parse(argv[2], &reset)) {
        fprintf(stderr, "Usage: ex4 STACK RESET\n");
        return 2;
    }

    const char *wrong = what_is_wrong(stack, reset);

    printf("%s\n", wrong == NULL ? "ok" : wrong);
    return wrong == NULL ? 0 : 1;
}
