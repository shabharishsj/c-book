#include <assert.h>
#include <stdbool.h>
#include <stdio.h>

void reverse(int list[], size_t count)
{
    for (size_t i = 0; i < count / 2; i++) {
        int kept = list[i];

        list[i] = list[count - 1 - i];
        list[count - 1 - i] = kept;
    }
}

bool equal(const int a[], const int b[], size_t count)
{
    for (size_t i = 0; i < count; i++) {
        if (a[i] != b[i]) {
            return false;
        }
    }
    return true;
}

int main(void)
{
    int even[] = {1, 2, 3, 4};
    int even_reversed[] = {4, 3, 2, 1};
    int odd[] = {1, 2, 3};
    int odd_reversed[] = {3, 2, 1};
    int one[] = {5};

    reverse(even, 4);
    assert(equal(even, even_reversed, 4));
    reverse(odd, 3);
    assert(equal(odd, odd_reversed, 3));
    reverse(one, 1);
    assert(one[0] == 5);
    reverse(one, 0);
    assert(one[0] == 5);
    printf("All tests passed.\n");
    return 0;
}
