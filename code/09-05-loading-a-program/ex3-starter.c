#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum { MAX = 4 };

static char names[MAX][16];
static int count;

static bool load(const char *name)
{
    if (count == MAX || strlen(name) >= sizeof names[0]) {
        return false;
    }
    strcpy(names[count], name);
    count++;
    return true;
}

int main(void)
{
    int loaded = 0;

    assert(load("lamp"));
    assert(load("fan"));
    assert((loaded = count) == 2);
    printf("%d loaded, first: %s\n", loaded, names[0]);
    return 0;
}
