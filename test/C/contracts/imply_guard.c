// RUN: %pallas-rv %s -o %t
// RUN: %t

/*@
requires _imply(p != 0, *p > 0);
@*/
int read_positive(int *p)
{
    return p ? *p : 0;
}

int main(void)
{
    int x = 3;
    return read_positive(0) != 0 || read_positive(&x) != 3;
}
