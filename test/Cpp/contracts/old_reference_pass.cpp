// RUN: %pallas-rv %s -o %t
// RUN: %t

/*@
requires steps >= 0;
ensures x == pallasSpec::_old(x) + steps;
ensures pallasSpec::_result<int>() == x;
@*/
int advance(int &x, int steps)
{
    x += steps;
    return x;
}

int main()
{
    int x = 7;
    return advance(x, 3) != 10;
}
