int first(const int *p)
{
    int value = *p;

    if (p == 0) {
        return -1;
    }
    return value;
}
