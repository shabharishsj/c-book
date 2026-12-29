#include <stdio.h>

int main(void)
{
    printf("lift.c:5:9: error: missing \"quote\"\n");
    printf("    5 | printf(Up\\n);\n");
    printf("      |        ^\n");
    return 1;
}
