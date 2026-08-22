/*   This program is free software: you can redistribute it and/or modify
 *    it under the terms of the GNU General Public License as published by
 *    the Free Software Foundation, either version 3 of the License, or
 *    (at your option) any later version.
 *
 *    This program is distributed in the hope that it will be useful,
 *    but WITHOUT ANY WARRANTY; without even the implied warranty of
 *    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *    GNU General Public License for more details.
 *
 *    You should have received a copy of the GNU General Public License
 *    along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */
#ifndef _IRQ
#define _IRQ

#include "idt.h"

/**
 * Classe que contém funções para a instalação das IRQs.
 */
class Irq {
  public:
    // Prot�tipos
    Irq(void);
    void inicializar(Idt& idt);
    void remapear_irqs(void);
    void instalar_funcao(int, void (*handler)(REGS* r));
    void desinstalar_funcao(int);
};

extern Irq irq;

#endif