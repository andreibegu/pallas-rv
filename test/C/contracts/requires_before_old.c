// RUN: %pallas-rv %s -o %t
// RUN: not --crash %t > %t.err 2>&1
// RUN: FileCheck %s < %t.err

/*@
declare DEF_OLD(int);
@*/

// CHECK: requires_before_old.c:[[#@LINE+3]]:1: Precondition failed in function increment.
/*@
requires amount > 0;
requires p != 0;
ensures *p == _old(int)(*p) + amount;
@*/
void increment(int *p, int amount)
{
    *p += amount;
}

int main(void)
{
    increment(0, 1);
    return 0;
}
