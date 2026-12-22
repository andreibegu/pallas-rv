// RUN: %pallas-rv %s -o %t
// RUN: not --crash %t > %t.err 2>&1
// RUN: FileCheck %s < %t.err

// CHECK: imply_fail.cpp:[[#@LINE+2]]:1: Postcondition failed
/*@
ensures pallasSpec::_imply(x > 0, pallasSpec::_result<int>() > pallasSpec::_old(x));
@*/
int increment(int x)
{
    return x;
}

int main()
{
    increment(2);
}
