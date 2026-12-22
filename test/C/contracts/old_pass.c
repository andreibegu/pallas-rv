// RUN: %pallas-rv %s -o %t
// RUN: %t

/*@
declare DEF_OLD(int);
declare DEF_RESULT(int);
@*/

/*@
ensures _result(int) == _old(int)(*p) + _old(int)(amount);
@*/
int add(int *p, int amount)
{
    *p += amount;
    return *p;
}

int main(void)
{
    int x = 4;
    return add(&x, 2) != 6;
}
