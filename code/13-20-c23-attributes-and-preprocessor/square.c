int slow_square(int x) [[unsequenced]];

int three_times(int a)
{
    return slow_square(a) + slow_square(a) + slow_square(a);
}
