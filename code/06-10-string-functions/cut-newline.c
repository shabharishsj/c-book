#include <stdio.h>
#include <string.h>

int main(void)
{
    char with[] = "hello\n";
    char without[] = "hello";

    with[strcspn(with, "\n")] = '\0';
    without[strcspn(without, "\n")] = '\0';
    printf("[%s] [%s]\n", with, without);
    return 0;
}
