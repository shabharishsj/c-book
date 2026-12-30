#include <stdio.h>

struct point {
    int x;
    int y;
};

struct drawing {
    struct point corner;
    const char *title;
    double scale;
};

int main(void)
{
    struct drawing d = {};
    int count = 0;

    if (scanf("%d", &count) != 1 || count < 1 || count > 100) {
        return 1;
    }

    int values[count] = {};

    printf("%d %d %.1f\n", d.corner.x, d.corner.y, d.scale);
    printf("%s\n", d.title == nullptr ? "no title" : d.title);
    printf("%d\n", values[count - 1]);
    d = (struct drawing){.title = "map"};
    printf("%s %d\n", d.title, d.corner.x);
    return 0;
}
