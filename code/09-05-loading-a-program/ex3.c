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
    if (!load("lamp") || !load("fan")) {
        fprintf(stderr, "cannot load\n");
        return 1;
    }

    int loaded = count;

    assert(loaded == 2);
    printf("%d loaded, first: %s\n", loaded, names[0]);
    return 0;
}
