#include <stdio.h>

typedef struct {
    int width;
    int height;
    char fill;
    char border;
    const char *title;
} Box;

static void print_box(const Box *box)
{
    Box b = *box;

    if (b.width == 0) {
        b.width = 10;
    }
    if (b.height == 0) {
        b.height = 3;
    }
    if (b.fill == '\0') {
        b.fill = ' ';
    }
    if (b.border == '\0') {
        b.border = '#';
    }

    if (b.title != NULL) {
        printf("%s\n", b.title);
    }
    for (int row = 0; row < b.height; row++) {
        for (int col = 0; col < b.width; col++) {
            int edge = row == 0 || row == b.height - 1 || col == 0 || col == b.width - 1;

            putchar(edge ? b.border : b.fill);
        }
        putchar('\n');
    }
}

int main(void)
{
    print_box(&(Box){0});
    print_box(&(Box){.width = 5, .fill = '.'});
    print_box(&(Box){.title = "Hi", .height = 2, .border = '*'});
    return 0;
}
