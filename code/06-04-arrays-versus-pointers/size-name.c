#include <stdio.h>

const char *size_name(int litres)
{
    if (litres < 10) {
        return "small";
    }
    return litres < 100 ? "medium" : "large";
}

int main(void)
{
    printf("%s %s %s\n", size_name(5), size_name(50), size_name(500));
    return 0;
}
