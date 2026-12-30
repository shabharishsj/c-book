#include <stdio.h>

int *make_list(void)
{
    int list[3] = {1, 2, 3};

    return list;
}

int main(void)
{
    int *numbers = make_list();

    if (numbers == NULL) {        /* NULL: "no address" */
        printf("no array arrived\n");
    }
    return 0;
}
