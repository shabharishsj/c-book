#include <stdio.h>

int main(void)
{
    int forms = 2;

    printf("/* This is not a comment. */\n");
    printf("// \"Neither is this.\"\n");
    printf("C has %d forms of comments.\n", forms);
    return forms;
}
