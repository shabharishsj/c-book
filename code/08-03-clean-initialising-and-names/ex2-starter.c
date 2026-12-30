#include <stdio.h>

/* Your code here: Action as a name for "function without parameters and result",
   and Entry for a structure with the members text and action */

static void help(void)
{
    printf("Nobody can help you.\n");
}

static void tea(void)
{
    printf("Milk or lemon?\n");
}

static void quit(void)
{
    printf("Bye.\n");
}

static const Entry menu[128] = {
    /* your code here */
};

int main(void)
{
    const char *typed = "txhq";

    for (int i = 0; typed[i] != '\0'; i++) {
        const Entry *entry = &menu[(unsigned char)typed[i]];

        if (entry->action == NULL) {
            printf("%c?\n", typed[i]);
        } else {
            printf("[%s] ", entry->text);
            entry->action();
        }
    }
    return 0;
}
