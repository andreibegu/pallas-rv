// RUN: %pallas-rv %s -o %t
// RUN: not --crash %t > %t.err 2>&1
// RUN: FileCheck %s < %t.err

// CHECK: ensures_result.cpp:[[#@LINE+2]]:1: Postcondition failed
/*@
ensures pallasSpec::_result<int>() == x + 1;
@*/
int increment(int x)
{
    if (x < 0)
        return 0;

    return x + 1;
}

int main()
{
    increment(3);
    increment(-3);
}
