// RUN: %pallas-rv %s -o %t
// RUN: %t

/*@
requires pallasSpec::_or(p == nullptr, *p > 0) == expected;
@*/
void check(int *p, bool expected)
{
}

int main()
{
    int x = 1;
    check(nullptr, true);
    check(&x, true);
    x = 0;
    check(&x, false);
}
