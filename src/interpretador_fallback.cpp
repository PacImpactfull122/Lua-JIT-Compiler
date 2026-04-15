#include "interpretador_fallback.h"

extern "C" {
#include "lua.h"
#include "lauxlib.h"
#include "lstate.h"
#include "lfunc.h"
#include "ldo.h"
}

ResultadoExecucao Interpretador_Fallback::executar(const Proto* proto, lua_State* L) {
    // * cria closure lua a partir do prototipo e chama via api padrao
    LClosure* closure = luaF_newLclosure(L, proto->sizeupvalues);
    closure->p = const_cast<Proto*>(proto);
    luaF_initupvals(L, closure);

    TValue obj;
    setclLvalue(L, &obj, closure);
    setobj2s(L, L->top.p, &obj);
    L->top.p++;

    int topo_antes = lua_gettop(L) - 1;
    int status = lua_pcall(L, 0, LUA_MULTRET, 0);

    if (status != LUA_OK) {
        lua_pop(L, 1);
        return {0, true, static_cast<int>(CodigoErro::FallbackInterpretador)};
    }

    int n_retornos = lua_gettop(L) - topo_antes;
    return {n_retornos, false, 0};
}
