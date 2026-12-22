// RUN: %pallas-rv %s -o %t
// RUN: not --crash %t > %t.err 2>&1
// RUN: FileCheck %s < %t.err

/*@
declare DEF_OLD(int);
@*/

// CHECK: old_fail.c:[[#@LINE+2]]:1: Postcondition failed in function increment.
/*@
ensures *p == _old(int)(*p);
@*/
void increment(int *p)
{
    (*p)++;
}

int main(void)
{
    int x = 4;
    increment(&x);
    return 0;
}
