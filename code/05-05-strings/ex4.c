#include <stdio.h>

void to_upper(char text[])
{
    for (int i = 0; text[i] != '\0'; i++) {
        if (text[i] >= 'a' && text[i] <= 'z') {
            text[i] = (char)(text[i] - 'a' + 'A');
        }
    }
}

int main(void)
{
    char greeting[] = "Hello, World 42!";
    char empty[] = "";

    to_upper(greeting);
    to_upper(empty);
    printf("%s\n[%s]\n", greeting, empty);
    return 0;
}
