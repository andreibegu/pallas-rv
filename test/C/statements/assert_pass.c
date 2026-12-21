// RUN: %pallas-rv %s -o %t
// RUN: %t

int main(void)
{
    int x = 0;
    x++;

    /*@
    assert x == 1;
    @*/
    x++;

    return x != 2;
}
