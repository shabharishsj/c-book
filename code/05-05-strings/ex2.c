#include <assert.h>
#include <stdio.h>

int replace(char text[], char old, char new_one)
{
    int count = 0;

    for (int i = 0; text[i] != '\0'; i++) {
        if (text[i] == old) {
            text[i] = new_one;
            count++;
        }
    }
    return count;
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
