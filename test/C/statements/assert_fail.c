// RUN: %pallas-rv %s -o %t
// RUN: not --crash %t > %t.err 2>&1
// RUN: FileCheck %s < %t.err

int main(void)
{
    int x = 0;
    x++;

    // CHECK: assert_fail.c:[[#@LINE+2]]:5: Assertion failed in function main.
    /*@
    assert x == 0;
    @*/
    x--;

    return 0;
}
