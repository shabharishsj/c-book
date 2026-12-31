#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { SIZE = 64 };

#define BASE 0x20000000ul

static unsigned char memory[SIZE];

static unsigned int sum_of(const char *text)
{
    unsigned int sum = 0;

    for (; *text != '\0'; text++) {
        sum += (unsigned char)*text;
    }
    return sum & 0xff;
}

static void answer(const char *content)
{
    printf("+ $%s#%02x\n", content, sum_of(content));
}

/* Cuts the line down to the content. NULL: not a right packet. */
static char *unpack(char *line)
{
    char *mark = NULL;
    char wanted[3] = "";

    line[strcspn(line, "\n")] = '\0';
    mark = strrchr(line, '#');
    if (line[0] != '$' || mark == NULL) {
        return NULL;
    }
    *mark = '\0';
    snprintf(wanted, sizeof wanted, "%02x", sum_of(line + 1));
    return strcmp(mark + 1, wanted) == 0 ? line + 1 : NULL;
}

/* Reads "ADDRESS,LENGTH". Returns what comes behind it, or NULL. */
static const char *parse_area(const char *text, unsigned long *place, unsigned long *length)
{
    char *end = NULL;
    unsigned long address = 0;

    if (!isxdigit((unsigned char)text[0])) {
        return NULL;
    }
    address = strtoul(text, &end, 16);
    if (*end != ',' || !isxdigit((unsigned char)end[1])) {
        return NULL;
    }
    *length = strtoul(end + 1, &end, 16);
    if (address < BASE || address - BASE >= SIZE || *length == 0
        || *length > SIZE - (address - BASE)) {
        return NULL;
    }
    *place = address - BASE;
    return end;
}

static void read_memory(const char *text)
{
    unsigned long place = 0;
    unsigned long length = 0;
    const char *rest = parse_area(text, &place, &length);
    char digits[2 * SIZE + 1] = "";

    if (rest == NULL || *rest != '\0') {
        answer("E01");
        return;
    }
    for (unsigned long i = 0; i < length; i++) {
        snprintf(digits + 2 * i, 3, "%02x", memory[place + i]);
    }
    answer(digits);
}

static void write_memory(const char *text)
{
    unsigned long place = 0;
    unsigned long length = 0;
    const char *rest = parse_area(text, &place, &length);

    if (rest == NULL || *rest != ':' || strlen(rest + 1) != 2 * length
        || strspn(rest + 1, "0123456789abcdefABCDEF") != 2 * length) {
        answer("E01");
        return;
    }
    for (unsigned long i = 0; i < length; i++) {
        const char pair[3] = {rest[1 + 2 * i], rest[2 + 2 * i], '\0'};

        memory[place + i] = (unsigned char)strtoul(pair, NULL, 16);
    }
    answer("OK");
}

int main(void)
{
    char line[220];

    for (int i = 0; i < SIZE; i++) {
        memory[i] = (unsigned char)i;
    }
    while (fgets(line, sizeof line, stdin) != NULL) {
        const char *content = unpack(line);

        if (content == NULL) {
            printf("-\n");
        } else if (content[0] == 'm') {
            read_memory(content + 1);
        } else if (content[0] == 'M') {
            write_memory(content + 1);
        } else if (strcmp(content, "?") == 0) {
            answer("S05");
        } else if (strcmp(content, "D") == 0) {
            answer("OK");
            return 0;
        } else {
            answer("");
        }
    }
    return 1;
}
