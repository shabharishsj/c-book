void benchmark(void)
{
    for (int i = 1; i < 100000000; i++) {
        int rest = 1000000007 % i;

        rest = rest * 3;
    }
}
