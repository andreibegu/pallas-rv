// RUN: %pallas-rv %s -o %t
// RUN: not --crash %t > %t.err 2>&1
// RUN: FileCheck %s < %t.err

int main(void)
{
    int i = 0;
    while (i < 4) {
        // CHECK: assert_loop.c:[[#@LINE+2]]:9: Assertion failed in function main.
        /*@
        assert i != 2;
        @*/
        i++;
    }

    return 0;
}
