int main(void)
{
    int a = 1;
    int b = 2;
    const int *looks = &a;
    int *const fixed = &a;

    looks = &b;
    *fixed = 5;
    *looks = 7;
    fixed = &b;
    return a + b;
}
