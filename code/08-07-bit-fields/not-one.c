#include <stdio.h>

struct options {
    int visible : 1;
    int locked : 1;
};

int main(void)
{
    struct options o = {0};

    o.visible = 1;
    if (o.visible == 1) {
        printf("visible\n");
    } else {
        printf("not visible: %d\n", o.visible);
    }
    return 0;
}
