#include <assert.h>
#include <stdio.h>

int replace(char text[], char old, char new_one)
{
    return 0;
}

int main(void)
{
    char path[] = "C:/users/ada";
    char empty[] = "";

    assert(replace(path, '/', '\\') == 2);
    assert(replace(path, '/', '\\') == 0);
    assert(replace(empty, 'a', 'b') == 0);
    printf("%s\n", path);
    return 0;
}
