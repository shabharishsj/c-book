#include <stdio.h>
#include <string.h>

static void change(int n, int *p, int a[])
{
    n = 100;
    *p += n;
    a[1] = 7 / 2;
}

int main(void)
{
    int n = 1;
    int m = 2;
    int a[] = {5, 6, 7};
    char text[10] = "abc";

    change(n, &m, a);
    text[1] = '\0';
    printf("%d %d %d\n", n, m, a[1]);
    printf("%zu %zu %s\n", strlen(text), sizeof text, text + 2);
    return 0;
}
