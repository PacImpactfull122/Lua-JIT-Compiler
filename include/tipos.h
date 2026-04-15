#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

extern "C" {
#include "lobject.h"
#include "lstate.h"
#include "lopcodes.h"
}

struct Instrucao {
    uint8_t  opcode;
    uint8_t  a;
    uint8_t  b;
    uint8_t  c;
    uint8_t  k;
    int32_t  bx;
    int32_t  sbx;
    int32_t  sj;
};

struct PrototipoDecodificado {
    std::vector<Instrucao> instrucoes;
    std::vector<TValue>    constantes;
    int                    n_registradores;
    bool                   tem_opcodes_nao_suportados;
    int                    primeiro_opcode_nao_suportado;
};

enum class ErroDecodificacao {
    Nenhum,
    OpcodeInvalido,
    IndiceForaDosLimites,
    VersaoIncompativel,
    PrototipoVazio,
};

struct ResultadoDecodificacao {
    std::optional<PrototipoDecodificado> prototipo;
    ErroDecodificacao                    erro;
};

struct BlocoCompilado {
    void*  endereco;
    size_t tamanho;
};

struct ResultadoExecucao {
    int  n_retornos;
    bool erro;
    int  codigo_erro;
};

enum class CodigoErro {
    Nenhum = 0,
    BytecodeInvalido,
    FalhaAlocacaoMemoria,
    FalhaMprotect,
    ExcecaoHardware,
    FallbackInterpretador,
};

struct Resultado {
    bool        sucesso;
    CodigoErro  codigo;
    std::string mensagem;
};
