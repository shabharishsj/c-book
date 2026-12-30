int set_both(int *restrict a, int *restrict b)
{
    *a = 1;
    *b = 2;
    return *a;
}
