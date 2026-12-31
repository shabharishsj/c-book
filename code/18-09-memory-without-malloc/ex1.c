#include <stdio.h>
#include <string.h>

enum { SIZE = 12 };

static char heap[SIZE + 1];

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
        heap[i] = heap[i] == name ? '.' : heap[i];
    }
}

int main(void)
{
    memset(heap, '.', SIZE);
    take('A', 3);
    take('B', 5);
    take('C', 3);
    give_back('A');
    give_back('C');
    printf("%s\n", heap);
    printf("%d\n", take('D', 2));
    printf("%d\n", take('E', 4));
    printf("%d\n", take('F', 3));
    printf("%s\n", heap);
    return 0;
}
