// RUN: %pallas-rv %s -o %t
// RUN: not --crash %t > %t.err 2>&1
// RUN: FileCheck %s < %t.err

// CHECK: nested_short_circuit.c:[[#@LINE+2]]:1: Precondition failed in function check.
/*@
requires _or(skip, _and(*p > 0, *p < 5));
@*/
void check(int skip, int *p)
{
}

int main(void)
{
    int x = 5;
    check(1, 0);
    check(0, &x);
    return 0;
}
