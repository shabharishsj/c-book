#include <stdio.h>

int main(void)
{
    char word[8] = "";
    int a = 0;
    int b = 0;
    int count = sscanf("12-34 apples", "%d-%d %7s", &a, &b, word);

    printf("%d %d %s\n", count, a + b, word);
    count = sscanf("56--7 pears", "%d-%d", &a, &b);
    printf("%d %d %d\n", count, a, b);
    return 0;
}
