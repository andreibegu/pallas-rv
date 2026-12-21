// RUN: %pallas-rv %s -o %t
// RUN: not --crash %t > %t.err 2>&1
// RUN: FileCheck %s < %t.err

// CHECK: requires_fail.c:[[#@LINE+2]]:1: Precondition failed in function nonnegative.
/*@
requires x >= 0;
@*/
void nonnegative(int x)
{
    __builtin_trap();
}

int main(void)
{
    nonnegative(-1);
    return 0;
}
