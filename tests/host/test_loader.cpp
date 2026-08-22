#include "hal/tipos.hpp"
#include <cassert>

int32_t main() {
    uint8_t invalido[4] = {0x00, 'E', 'L', 'F'};
    assert(invalido[0] != 0x7F);

    uint8_t valido[4] = {0x7F, 'E', 'L', 'F'};
    assert(valido[0] == 0x7F);
    assert(valido[1] == 'E');
    assert(valido[2] == 'L');
    assert(valido[3] == 'F');

    return 0;
}
