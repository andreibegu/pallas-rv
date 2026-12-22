// RUN: %pallas-rv %s -o %t
// RUN: not --crash %t > %t.err 2>&1
// RUN: FileCheck %s < %t.err

// CHECK: old_reference_fail.cpp:[[#@LINE+2]]:1: Postcondition failed
/*@
ensures x == pallasSpec::_old(x);
@*/
void update(const int &x, int &y)
{
    y++;
}

int main()
{
    int value = 7;
    update(value, value);
}
