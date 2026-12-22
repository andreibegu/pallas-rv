// RUN: %pallas-rv %s -o %t
// RUN: not --crash %t > %t.err 2>&1
// RUN: FileCheck %s < %t.err

void increment(int &x)
{
    const auto before = x;
    ++x;

    // CHECK: assert_reference.cpp:[[#@LINE+2]]:5: Assertion failed
    /*@
    assert x == before;
    @*/
}

int main()
{
    int x = 1;
    increment(x);
}
