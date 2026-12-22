// RUN: %pallas-rv %s -o %t
// RUN: not --crash %t > %t.err 2>&1
// RUN: FileCheck %s < %t.err

/*@
requires x < 0;
@*/
int sign(double x)
{
    return -1;
}

// CHECK: requires_overload.cpp:[[#@LINE+2]]:1: Precondition failed
/*@
requires x > 0;
@*/
int sign(int x)
{
    return 1;
}

int main()
{
    sign(-1.0);
    sign(-1);
}
