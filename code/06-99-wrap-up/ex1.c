#include <assert.h>
#include <ctype.h>
#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { MAX_WORDS = 1000, WIDTH = 32 };

/* The table: words[i] has occurred counts[i] times. */
static char words[MAX_WORDS][WIDTH];
static int counts[MAX_WORDS];
static size_t used = 0;
static bool overflow = false;

typedef bool (*Before)(size_t a, size_t b);

/* ---- decisions ---- */

static bool belongs_to_word(int c)
{
    return isalnum(c) || c == '\'' || c >= 128;
}

static bool is_continuation(int c)
{
    return (c & 0xC0) == 0x80;
}

static bool by_name(size_t a, size_t b)
{
    return strcmp(words[a], words[b]) < 0;
}

static bool by_count(size_t a, size_t b)
{
    return counts[a] != counts[b] ? counts[a] > counts[b] : by_name(a, b);
}

/* Is text a whole number from low to high, and nothing else? */
static bool parse_int(const char *text, int low, int high, int *result)
{
    char *end = NULL;

    errno = 0;
    long n = strtol(text, &end, 10);

    if (end == text || *end != '\0' || errno == ERANGE || n < low || n > high) {
        return false;
    }
    *result = (int)n;
    return true;
}

/* ---- the table ---- */

static void enter_word(const char *word)
{
    size_t i = 0;

    while (i < used && strcmp(words[i], word) != 0) {
        i++;
    }
    if (i == used) {
        if (used == MAX_WORDS) {
            overflow = true;
            return;
        }
        strcpy(words[i], word);    /* fits: word comes from an array of WIDTH */
        used++;
    }
    counts[i]++;
}

/* Fills order with the rows of the table, sorted by the rule. */
static void sort_rows(size_t order[], Before before)
{
    for (size_t i = 0; i < used; i++) {
        size_t place = i;

        while (place > 0 && before(i, order[place - 1])) {
            order[place] = order[place - 1];
            place--;
        }
        order[place] = i;
    }
}

static void print_rows(Before before, size_t limit)
{
    size_t order[MAX_WORDS] = {0};

    sort_rows(order, before);
    for (size_t i = 0; i < used && i < limit; i++) {
        printf("%5d %s\n", counts[order[i]], words[order[i]]);
    }
}

/* ---- reading ---- */

static void read_text(long *lines, long *word_count, long *characters)
{
    char word[WIDTH] = "";
    size_t length = 0;      /* stored bytes of the current word */
    bool full = false;      /* the current word is longer than WIDTH - 1 */
    int last = '\n';
    int c = getchar();

    while (c != EOF) {
        *characters += is_continuation(c) ? 0 : 1;
        *lines += c == '\n' ? 1 : 0;

        if (belongs_to_word(c)) {
            if (!full && length == WIDTH - 1) {
                full = true;
                if (is_continuation(c)) {
                    /* do not keep half a character */
                    while (length > 0 && is_continuation((unsigned char)word[length - 1])) {
                        length--;
                    }
                    length -= length > 0 ? 1 : 0;
                }
            }
            if (!full) {
                word[length] = (char)tolower(c);
                length++;
            }
        } else if (length > 0) {
            word[length] = '\0';
            enter_word(word);
            *word_count += 1;
            length = 0;
            full = false;
        }
        last = c;
        c = getchar();
    }
    if (length > 0) {
        word[length] = '\0';
        enter_word(word);
        *word_count += 1;
    }
    *lines += last != '\n' ? 1 : 0;
}

int main(int argc, char *argv[])
{
    int top = 0;
    bool all = false;
    long lines = 0;
    long word_count = 0;
    long characters = 0;

    if (argc == 3 && strcmp(argv[1], "-t") == 0 && parse_int(argv[2], 1, MAX_WORDS, &top)) {
        /* top has been set */
    } else if (argc == 2 && strcmp(argv[1], "-a") == 0) {
        all = true;
    } else if (argc > 1) {
        fprintf(stderr, "Usage: words [-a | -t NUMBER] < text\n"
                        "  -a         list all words\n"
                        "  -t NUMBER  list the most frequent words (1 to %d)\n", MAX_WORDS);
        return 1;
    }

    read_text(&lines, &word_count, &characters);
    printf("lines %ld\nwords %ld\ncharacters %ld\n", lines, word_count, characters);

    if (all) {
        print_rows(by_name, used);
    } else if (top > 0) {
        print_rows(by_count, (size_t)top);
    }
    if (overflow) {
        fprintf(stderr, "Only the first %d different words were listed.\n", MAX_WORDS);
    }
    return 0;
}
