int sum(const int *list, int count)
{
    int total = 0;

    for (int i = 0; i < count; i++) {
        total += list[i];
    }
    return total;
}

int largest(const int *list, int count)
{
    int best = list[0];

    for (int i = 1; i < count; i++) {
        if (list[i] > best) {
            best = list[i];
        }
    }
    return best;
}
