#pragma once

#include "tipos.h"

extern "C" {
#include "lua.h"
#include "lobject.h"
}

class Interpretador_Fallback {
public:
    ResultadoExecucao executar(const Proto* proto, lua_State* L);
};
