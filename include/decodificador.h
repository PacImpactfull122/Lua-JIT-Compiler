#pragma once

#include "tipos.h"

class Decodificador {
public:
    ResultadoDecodificacao decodificar(const Proto* proto) const;

private:
    bool            opcode_suportado(uint8_t op) const;
    ErroDecodificacao validar_operandos(const Instrucao& inst,
                                        int n_constantes,
                                        int n_registradores) const;
};
