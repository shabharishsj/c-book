#include <stdio.h>

enum { MAX = 100000 };

int main(void)
{
    static int numbers[MAX];
    long long wanted = 0;
    int n = 0;

    if (scanf("%lld %d", &wanted, &n) != 2 || n < 0 || n > MAX) {
        return 1;
    }
    for (int i = 0; i < n; i++) {
        if (scanf("%d", &numbers[i]) != 1 || (i > 0 && numbers[i] < numbers[i - 1])) {
            return 1;
        }
    }

    int low = 0;
    int high = n - 1;

    while (low < high) {
        long long sum = (long long)numbers[low] + numbers[high];

        if (sum == wanted) {
            printf("%d %d\n", numbers[low], numbers[high]);
            return 0;
        }
        if (sum < wanted) {
            low++;
        } else {
            high--;
        }
    }
    printf("none\n");
    return 0;
}
