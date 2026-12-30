#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct person {
    char name[4];
    int age;
};

static int table[4] = {1, 2, 3, 4};
static volatile int one = 1;    /* the compiler must not know the value */

static void run(int number)
{
    int local[4] = {0};
    int *heap = malloc(4 * sizeof *heap);
    struct person ada = {"Ada", 36};
    char *letters = ada.name;
    int big = INT_MAX;

    if (heap == NULL) {
        exit(EXIT_FAILURE);
    }
    switch (number) {
    case 1:
        printf("heap: one behind the end\n");
        heap[3 + one] = 7;
        break;
    case 2:
        printf("heap: used after free\n");
        free(heap);
        heap[one] = 7;
        return;
    case 3:
        printf("heap: never freed\n");
        heap = NULL;
        break;
    case 4:
        printf("heap: read before written\n");
        if (heap[one] == 7) {
            printf("seven\n");
        }
        break;
    case 5:
        printf("stack: one behind the end\n");
        local[3 + one] = 7;
        break;
    case 6:
        printf("global: one behind the end\n");
        table[3 + one] = 7;
        break;
    case 7:
        printf("overflow of an int\n");
        big += one;
        break;
    case 8:
        printf("inside a structure\n");
        letters[3 + one] = 'x';         /* this is already ada.age */
        break;
    default:
        break;
    }
    if (big == ada.age || local[0] == 1) {
        printf("never\n");
    }
    free(heap);
}

int main(int argc, char *argv[])
{
    run(argc > 1 ? atoi(argv[1]) : 0);
    return 0;
}
