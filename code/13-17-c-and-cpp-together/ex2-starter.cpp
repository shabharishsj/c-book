#include <stdio.h>
#include <stdlib.h>

enum mode { OFF, HEATING, COOLING };

int main(void)
{
    int count = 3;
    enum mode *class = malloc(count * sizeof *class);

    if (class == NULL) {
        return 1;
    }
    for (int i = 0; i < count; i++) {
        class[i] = i;
    }
    printf("%d %d\n", class[0], class[2]);
    free(class);
    return 0;
}
