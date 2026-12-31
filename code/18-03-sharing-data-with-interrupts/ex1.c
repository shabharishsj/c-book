#include <stdio.h>

static int run(const char *story)
{
    int n = 0;
    int copy = 0;

    for (; *story != '\0'; story++) {
        switch (*story) {
        case 'L':
            copy = n;
            break;
        case 'A':
            copy++;
            break;
        case 'S':
            n = copy;
            break;
        case 'I':
            n++;
            break;
        }
    }
    return n;
}

int main(void)
{
    printf("%d %d %d %d\n", run("ILAS"), run("LIAS"), run("LASILAS"), run("LIIIAS"));
    return 0;
}
