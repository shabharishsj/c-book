#include <cstdio>
#include <cstdlib>

extern "C" {
static int compare(const void *a, const void *b)
{
    int x = *static_cast<const int *>(a);
    int y = *static_cast<const int *>(b);

    return (x > y) - (x < y);
}
}

int main()
{
    int values[] = {30, 4, 17};

    std::qsort(values, 3, sizeof values[0], compare);
    std::printf("%d %d %d\n", values[0], values[1], values[2]);
}
