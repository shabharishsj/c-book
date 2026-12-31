#include <stdbool.h>
#include <stdio.h>

enum { STEP = 100, TIME = 300 };

int main(void)
{
    const char *keys = "k..k.k.....k....";
    bool on = false;
    int off_at = 0;

    for (int i = 0; keys[i] != '\0'; i++) {
        int now = i * STEP;

        if (on && now == off_at) {
            on = false;
            printf("%d off\n", now);
        }
        if (keys[i] == 'k') {
            off_at = now + TIME;
            if (!on) {
                printf("%d on\n", now);
            }
            on = true;
        }
    }
    return 0;
}
