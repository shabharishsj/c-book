#include <stdio.h>

/* below 0: a comes first. 0: equal. above 0: b comes first. */
int compare_texts(const char a[], const char b[])
{
    size_t i = 0;

    while (a[i] != '\0' && a[i] == b[i]) {
        i++;
    }
    return (unsigned char)a[i] - (unsigned char)b[i];
}

int main(void)
{
    printf("%d\n", compare_texts("apple", "banana") < 0);
    printf("%d\n", compare_texts("cat", "cat") == 0);
    printf("%d\n", compare_texts("cats", "cat") > 0);
    printf("%d\n", compare_texts("Zebra", "ant") < 0);
    return 0;
}
