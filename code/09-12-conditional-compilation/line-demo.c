#include <stdio.h>

int main(void)
{
    printf("%s:%d\n", __FILE__, __LINE__);
#line 500 "recipe.txt"
    printf("%s:%d\n", __FILE__, __LINE__);
    return 0;
}
