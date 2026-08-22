#ifndef FESO_TIPOS_HPP
#define FESO_TIPOS_HPP

#include "feso/inteiros.hpp"

namespace feso {

using Pid             = uint32_t;
using EnderecoVirtual = uint32_t;
using EnderecoFisico  = uint32_t;

enum class EstadoProcesso : uint8_t {
    NaoIniciado = 0,
    Pronto      = 1,
    Esperando   = 2,
    Executando  = 3,
    Finalizado  = 4,
};

enum class TipoProcesso : uint8_t {
    Driver  = 0,
    Usuario = 1,
    Idle    = 2,
};

enum class ResultadoProcesso : int {
    Sucesso         = 1,
    FormatoInvalido = 2,
    SemMemoria      = 3,
};

enum class ResultadoVfs : int {
    Sucesso              = 1,
    ArquivoExterno       = -2,
    Eof                  = -2,
    PosicaoInvalida      = -5,
    ArquivoFechado       = -6,
    ArquivoAberto        = -7,
    DirNaoEncontrado     = -8,
    SemPermissao         = -9,
    ErrTamMaxDir         = -10,
    ErrArqNaoEncontrado  = -11,
    NomeInvalido         = -12,
    TentativaEscreverPasta = -13,
};

} // namespace feso

#endif
