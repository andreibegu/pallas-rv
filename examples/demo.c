/*@
declare DEF_RESULT(int);
@*/

/*@
requires x >= 0;
ensures _result(int) == x + 1;
@*/
int increment(int x)
{
    /*@
    assert x >= 0;
    @*/
    return x + 1;
}

int main(void)
{
    return increment(0) - 1;
}
