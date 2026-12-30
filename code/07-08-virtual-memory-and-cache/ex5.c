#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

enum { PLACES = 8, LINE = 64, ROWS = 32, COLS = 32 };

static size_t lines[PLACES];

void cache_clear(void)
{
    for (int i = 0; i < PLACES; i++) {
        lines[i] = SIZE_MAX;    /* no real line has this number */
    }
}

bool cache_access(size_t address)
{
    size_t line = address / LINE;
    size_t place = line % PLACES;

    if (lines[place] == line) {
        return true;
    }
    lines[place] = line;
    return false;
}

size_t address_of(size_t r, size_t c)
{
    return (r * COLS + c) * 4;
}

int main(void)
{
    int hits = 0;

    cache_clear();
    for (size_t r = 0; r < ROWS; r++) {
        for (size_t c = 0; c < COLS; c++) {
            hits += cache_access(address_of(r, c)) ? 1 : 0;
        }
    }
    printf("rows    %d hits\n", hits);

    hits = 0;
    cache_clear();
    for (size_t c = 0; c < COLS; c++) {
        for (size_t r = 0; r < ROWS; r++) {
            hits += cache_access(address_of(r, c)) ? 1 : 0;
        }
    }
    printf("columns %d hits\n", hits);
    return 0;
}
