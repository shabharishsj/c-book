#include <stdio.h>

int main(void)
{
    int number = 1000000;
    FILE *text = fopen("text.tmp", "w");
    FILE *binary = fopen("binary.tmp", "wb");

    if (text == NULL || binary == NULL) {
        return 1;
    }
    fprintf(text, "%d", number);
    fwrite(&number, sizeof number, 1, binary);
    printf("text: %ld bytes, binary: %ld bytes\n", ftell(text), ftell(binary));
    fclose(text);
    fclose(binary);
    remove("text.tmp");
    remove("binary.tmp");
    return 0;
}
