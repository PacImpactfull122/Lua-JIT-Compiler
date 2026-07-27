#pragma once

#include "tipos.h"
#include <unordered_map>

class Gerador_Codigo {
public:
    size_t gerar(const PrototipoDecodificado& proto,
                 uint8_t* buffer,
                 size_t   capacidade);

    size_t gerar_com_alocacao(const PrototipoDecodificado& proto,
                               uint8_t* buffer,
                               size_t   capacidade);

private:
    void emitir_prologo(uint8_t* buf, size_t& pos);
    void emitir_epilogo(uint8_t* buf, size_t& pos);

    void emitir_add(uint8_t* buf, size_t& pos, const Instrucao& inst);
    void emitir_sub(uint8_t* buf, size_t& pos, const Instrucao& inst);
    void emitir_mul(uint8_t* buf, size_t& pos, const Instrucao& inst);
    void emitir_div(uint8_t* buf, size_t& pos, const Instrucao& inst);
    void emitir_mod(uint8_t* buf, size_t& pos, const Instrucao& inst);
    void emitir_idiv(uint8_t* buf, size_t& pos, const Instrucao& inst);
    void emitir_unm(uint8_t* buf, size_t& pos, const Instrucao& inst);

    void emitir_loadk(uint8_t* buf, size_t& pos, const Instrucao& inst,
                      const std::vector<TValue>& constantes);
    void emitir_loadnil(uint8_t* buf, size_t& pos, const Instrucao& inst);
    void emitir_loadbool(uint8_t* buf, size_t& pos, const Instrucao& inst, bool valor);
    void emitir_move(uint8_t* buf, size_t& pos, const Instrucao& inst);

    void emitir_jmp(uint8_t* buf, size_t& pos, const Instrucao& inst);
    void emitir_forprep(uint8_t* buf, size_t& pos, const Instrucao& inst);
    void emitir_forloop(uint8_t* buf, size_t& pos, const Instrucao& inst);

    void emitir_eq(uint8_t* buf, size_t& pos, const Instrucao& inst);
    void emitir_lt(uint8_t* buf, size_t& pos, const Instrucao& inst);
    void emitir_le(uint8_t* buf, size_t& pos, const Instrucao& inst);

    void emitir_gettabup(uint8_t* buf, size_t& pos, const Instrucao& inst);
    void emitir_settabup(uint8_t* buf, size_t& pos, const Instrucao& inst);

    void emitir_return(uint8_t* buf, size_t& pos, const Instrucao& inst);
    void emitir_return0(uint8_t* buf, size_t& pos);
    void emitir_return1(uint8_t* buf, size_t& pos, const Instrucao& inst);
    void emitir_call(uint8_t* buf, size_t& pos, const Instrucao& inst);

    void emitir_chamada_fallback(uint8_t* buf, size_t& pos, const Instrucao& inst);

    void emitir_byte(uint8_t* buf, size_t& pos, uint8_t b);
    void emitir_u32(uint8_t* buf, size_t& pos, uint32_t v);
    void emitir_u64(uint8_t* buf, size_t& pos, uint64_t v);
    void emitir_i32(uint8_t* buf, size_t& pos, int32_t v);

    void carregar_xmm(uint8_t* buf, size_t& pos, uint8_t xmm_dst, uint8_t reg_lua);
    void salvar_xmm(uint8_t* buf, size_t& pos, uint8_t reg_lua, uint8_t xmm_src);

    size_t capacidade_max_ = 0;
    std::unordered_map<uint8_t, uint8_t> mapa_aloc_;
    std::unordered_map<uint8_t, bool> spill_aloc_;
};
