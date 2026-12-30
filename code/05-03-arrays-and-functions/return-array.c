#include <stdio.h>

int *make_list(void)
{
    int list[3] = {1, 2, 3};

    return list;
}

int main(void)
{
    int *numbers = make_list();

    printf("%s\n", numbers == NULL ? "nothing" : "something");
    return 0;
}
