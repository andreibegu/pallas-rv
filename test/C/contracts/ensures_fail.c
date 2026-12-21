// RUN: %pallas-rv %s -o %t
// RUN: not --crash %t > %t.err 2>&1
// RUN: FileCheck %s < %t.err

/*@
declare DEF_RESULT(int);
@*/

// CHECK: ensures_fail.c:[[#@LINE+2]]:1: Postcondition failed in function increment.
/*@
ensures _result(int) == x + 1;
@*/
int increment(int x)
{
    return x;
}

int main(void)
{
    increment(4);
    return 0;
}
