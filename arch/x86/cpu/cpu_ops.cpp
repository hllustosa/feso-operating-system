#include "hal/interrupt.hpp"

namespace hal {

void cpu_habilitar_interrupcoes()
{
    __asm__ __volatile__("sti");
}

void cpu_desabilitar_interrupcoes()
{
    __asm__ __volatile__("cli");
}

} // namespace hal
