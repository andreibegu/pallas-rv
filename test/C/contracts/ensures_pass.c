// RUN: %pallas-rv %s -o %t
// RUN: %t

/*@
declare DEF_RESULT(int);
@*/

/*@
ensures _result(int) == x + 1;
@*/
int increment(int x)
{
    x++;
    return x;
}

int main(void)
{
    return increment(4) != 5;
}
