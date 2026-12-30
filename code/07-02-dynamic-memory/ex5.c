#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

/* The caller must give the result back with free. */
int *merge_new(const int *a, size_t na, const int *b, size_t nb)
{
    if (na + nb == 0) {
        return NULL;
    }

    int *result = malloc((na + nb) * sizeof *result);
    size_t i = 0;
    size_t k = 0;

    if (result == NULL) {
        return NULL;
    }
    while (i < na || k < nb) {
        if (k == nb || (i < na && a[i] <= b[k])) {
            result[i + k] = a[i];
            i++;
        } else {
            result[i + k] = b[k];
            k++;
        }
    }
    return result;
}

/* The caller must give the result back with free. */
int *sorted_copy(const int *list, size_t count)
{
    if (count <= 1) {
        return merge_new(list, count, NULL, 0);
    }

    size_t half = count / 2;
    int *left = sorted_copy(list, half);
    int *right = sorted_copy(list + half, count - half);
    int *result = NULL;

    if (left != NULL && right != NULL) {
        result = merge_new(left, half, right, count - half);
    }
    free(left);
    free(right);
    return result;
}

int main(void)
{
    const int list[] = {5, 3, 9, 1, 7, 7, 0, -4, 12, 2};
    size_t count = sizeof list / sizeof list[0];
    int *sorted = sorted_copy(list, count);

    if (sorted == NULL) {
        return 1;
    }
    for (size_t i = 0; i < count; i++) {
        assert(i == 0 || sorted[i - 1] <= sorted[i]);
        printf("%d ", sorted[i]);
    }
    printf("\n");
    free(sorted);
    return 0;
}
