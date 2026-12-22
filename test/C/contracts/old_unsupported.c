// RUN: not %pallas-rv %s -o %t > %t.err 2>&1
// RUN: FileCheck %s < %t.err
// CHECK: error: Unsupported old expression

/*@
declare DEF_OLD(int);
@*/

int twice(int x)
{
    return 2 * x;
}

/*@
ensures x == _old(int)(twice(x));
@*/
int identity(int x)
{
    return x;
}

int main(void)
{
    return identity(0);
}
