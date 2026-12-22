// RUN: %pallas-rv %s -o %t
// RUN: %t

/*@
requires _and(p != 0, *p > 0) == expected;
@*/
void check(int *p, int expected)
{
}

int main(void)
{
    int x = 1;
    check(0, 0);
    check(&x, 1);
    x = 0;
    check(&x, 0);
    return 0;
}
