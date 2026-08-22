#include <cassert>

int main()
{
    unsigned char invalido[4] = {0x00, 'E', 'L', 'F'};
    assert(invalido[0] != 0x7F);

    unsigned char valido[4] = {0x7F, 'E', 'L', 'F'};
    assert(valido[0] == 0x7F);
    assert(valido[1] == 'E');
    assert(valido[2] == 'L');
    assert(valido[3] == 'F');

    return 0;
}
