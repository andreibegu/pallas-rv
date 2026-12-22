// RUN: %pallas-rv %s -o %t
// RUN: %t

typedef struct Counter {
    int id;
    int value;
} Counter;

/*@
declare DEF_OLD(int);
@*/

/*@
ensures counter->value == _old(int)(counter->value + values[i]);
@*/
void consume(Counter *counter, int *values, int i)
{
    counter->value += values[i];
    values[i] = 0;
}

int main(void)
{
    Counter counter = {1, 4};
    int values[] = {2, 7};
    consume(&counter, values, 1);
    return counter.value != 11;
}
