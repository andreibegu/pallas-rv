// RUN: %pallas-rv %s -o %t
// RUN: %t

/*@
requires x >= 0;
@*/
int identity(int x)
{
    return x;
}

int main(void)
{
    return identity(0);
}
