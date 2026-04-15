#pragma once

#include "tipos.h"
#include "gerenciador_memoria.h"

extern "C" {
#include "lua.h"
}

class Executor {
public:
    ResultadoExecucao executar(const BlocoCompilado& bloco, lua_State* L,
                               Gerenciador_Memoria& mem);

private:
    static void handler_sinal(int sig, siginfo_t* info, void* ctx);

    static thread_local bool em_execucao_jit_;
    static thread_local int  ultimo_sinal_;
};
