#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum { STEPS = 5 };

static int temperature = 20;
static int old[STEPS];
static int count = 0;

static void change(int value)
{
    /* your code here */
    (void)old;
    (void)count;
    temperature = value;
}

static bool undo(void)
{
    /* your code here */
    return false;
}

int main(void)
{
    for (int t = 21; t <= 27; t++) {
        change(t);
    }
    printf("%d\n", temperature);
    while (undo()) {
        printf("%d ", temperature);
    }
    printf("\n%d\n", undo());
    return 0;
}
