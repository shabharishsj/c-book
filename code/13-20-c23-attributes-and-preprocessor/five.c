#include <stdio.h>
#include <stdlib.h>

[[nodiscard("the memory must be freed")]]
static char *make_buffer(size_t size)
{
    return calloc(size, 1);
}

[[deprecated("use make_buffer")]]
static char *old_buffer(void)
{
    return calloc(100, 1);
}

[[noreturn]] static void stop(const char *reason)
{
    fprintf(stderr, "%s\n", reason);
    exit(EXIT_FAILURE);
}

static int points_for(int medal, [[maybe_unused]] int year)
{
    int points = 0;

    switch (medal) {
    case 1:
        points += 2;
        [[fallthrough]];
    case 2:
        points += 1;
        [[fallthrough]];
    case 3:
        points += 1;
        break;
    default:
        stop("unknown medal");
    }
    return points;
}

int main(void)
{
    make_buffer(100);
    free(old_buffer());
    return points_for(1, 2024);
}
