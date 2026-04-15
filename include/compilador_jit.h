#pragma once

#include "tipos.h"
#include "decodificador.h"
#include "gerador_codigo.h"
#include "gerenciador_memoria.h"
#include "executor.h"
#include "interpretador_fallback.h"

#include <unordered_map>

extern "C" {
#include "lua.h"
#include "lobject.h"
}

class Compilador_JIT {
public:
    explicit Compilador_JIT(lua_State* L);
    ~Compilador_JIT();

    ResultadoExecucao executar_funcao(const Proto* proto, lua_State* L);

    size_t total_blocos_cache() const { return cache_.size(); }

private:
    BlocoCompilado* obter_ou_compilar(const Proto* proto);

    Decodificador        decodificador_;
    Gerador_Codigo       gerador_;
    Gerenciador_Memoria  gerenciador_memoria_;
    Executor             executor_;
    Interpretador_Fallback fallback_;

    std::unordered_map<const Proto*, BlocoCompilado> cache_;
    lua_State* L_;
};
