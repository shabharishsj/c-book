#include <stdbool.h>
#include <stdio.h>

static volatile bool flag;
static volatile unsigned int happened;

static void handler(void)
{
    flag = true;
    happened++;
}

int main(void)
{
    const char *story = "TMTTMMTTTM";
    unsigned int with_flag = 0;
    unsigned int done = 0;

    for (; *story != '\0'; story++) {
        if (*story == 'T') {
            handler();
            continue;
        }
        if (flag) {
            flag = false;
            with_flag++;
        }
        while (done != happened) {
            done++;
        }
    }
    printf("happened %u, with flag %u, with counter %u\n", happened, with_flag, done);
    return 0;
}
