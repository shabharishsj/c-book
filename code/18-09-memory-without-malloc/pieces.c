#include <stdio.h>
#include <string.h>

enum { SIZE = 40 };

static char heap[SIZE + 1];

/* Takes the first gap with so many places. Returns -1 if there is none. */
static int take(char name, int count)
{
    int free_places = 0;

    for (int i = 0; i < SIZE; i++) {
        free_places = heap[i] == '.' ? free_places + 1 : 0;
        if (free_places == count) {
            memset(heap + i - count + 1, name, (size_t)count);
            return i - count + 1;
        }
    }
    return -1;
}

static void give_back(char name)
{
    for (int i = 0; i < SIZE; i++) {
        if (heap[i] == name) {
            heap[i] = '.';
        }
    }
}

int main(void)
{
    int free_places = 0;

    memset(heap, '.', SIZE);
    for (char name = 'A'; name <= 'J'; name++) {
        take(name, 4);
    }
    printf("%s\n", heap);
    for (char name = 'A'; name <= 'J'; name += 2) {
        give_back(name);
    }
    printf("%s\n", heap);
    for (int i = 0; i < SIZE; i++) {
        free_places += heap[i] == '.';
    }
    printf("%d are free. 5 in a row? %s\n", free_places, take('X', 5) == -1 ? "no" : "yes");
    return 0;
}
