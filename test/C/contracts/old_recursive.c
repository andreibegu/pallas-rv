// RUN: %pallas-rv %s -o %t
// RUN: %t

/*@
declare DEF_OLD(int);
declare DEF_RESULT(int);
@*/

/*@
ensures *p == _old(int)(*p) + steps;
ensures _result(int) == *p;
@*/
int advance(int *p, int steps)
{
    if (steps == 0)
        return *p;

    (*p)++;
    return advance(p, steps - 1);
}

int main(void)
{
    int x = 7;
    return advance(&x, 3) != 10;
}
