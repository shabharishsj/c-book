#include <stdio.h>
#include <stdlib.h>

#define ASSERT_LE(a, b) \
    do { \
        long long left_ = (a); \
        long long right_ = (b); \
        if (left_ > right_) { \
            fprintf(stderr, "%s:%d: %s <= %s failed: %lld > %lld\n", \
                    __FILE__, __LINE__, #a, #b, left_, right_); \
            abort(); \
        } \
    } while (0)

int main(void)
{
    int count = 9;
    int capacity = 8;

    ASSERT_LE(count, capacity);
    printf("fine\n");
    return 0;
}
