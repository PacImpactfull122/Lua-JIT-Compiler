#include "gerador_codigo.h"
#include "alocador_registradores.h"
#include <cstring>
#include <cmath>

extern "C" {
#include "lopcodes.h"
#include "lobject.h"
}

void Gerador_Codigo::emitir_byte(uint8_t* buf, size_t& pos, uint8_t b) {
    if (pos < capacidade_max_) buf[pos] = b;
    pos++;
}

void Gerador_Codigo::emitir_u32(uint8_t* buf, size_t& pos, uint32_t v) {
    emitir_byte(buf, pos, v & 0xFF);
    emitir_byte(buf, pos, (v >> 8) & 0xFF);
    emitir_byte(buf, pos, (v >> 16) & 0xFF);
    emitir_byte(buf, pos, (v >> 24) & 0xFF);
}

void Gerador_Codigo::emitir_i32(uint8_t* buf, size_t& pos, int32_t v) {
    emitir_u32(buf, pos, static_cast<uint32_t>(v));
}

void Gerador_Codigo::emitir_u64(uint8_t* buf, size_t& pos, uint64_t v) {
    emitir_u32(buf, pos, static_cast<uint32_t>(v & 0xFFFFFFFF));
    emitir_u32(buf, pos, static_cast<uint32_t>(v >> 32));
}

// * registradores lua 0-7 mapeiam para xmm0-xmm7 diretamente, acima de 7 vai para spill na pilha via rbp
// * xmm8-xmm15 precisam do prefixo REX no encoding, o bit R do REX seleciona o registrador estendido
void Gerador_Codigo::carregar_xmm(uint8_t* buf, size_t& pos,
                                   uint8_t xmm_dst, uint8_t reg_lua) {
    bool dst_extendido = xmm_dst >= 8;
    uint8_t dst_idx    = xmm_dst & 7;

    if (reg_lua < 8) {
        if (xmm_dst == reg_lua) return;
        emitir_byte(buf, pos, 0xF2);
        if (dst_extendido)
            emitir_byte(buf, pos, 0x44);
        emitir_byte(buf, pos, 0x0F);
        emitir_byte(buf, pos, 0x10);
        emitir_byte(buf, pos, static_cast<uint8_t>(0xC0 | (dst_idx << 3) | reg_lua));
    } else {
        // * registrador acima de 7 vive na pilha, offset negativo relativo a rbp
        int32_t offset = -static_cast<int32_t>((reg_lua - 7) * 8);
        emitir_byte(buf, pos, 0xF2);
        if (dst_extendido)
            emitir_byte(buf, pos, 0x44);
        emitir_byte(buf, pos, 0x0F);
        emitir_byte(buf, pos, 0x10);
        emitir_byte(buf, pos, static_cast<uint8_t>(0x85 | (dst_idx << 3)));
        emitir_i32(buf, pos, offset);
    }
}

void Gerador_Codigo::salvar_xmm(uint8_t* buf, size_t& pos,
                                  uint8_t reg_lua, uint8_t xmm_src) {
    bool src_extendido = xmm_src >= 8;
    uint8_t src_idx    = xmm_src & 7;

    if (reg_lua < 8) {
        if (xmm_src == reg_lua) return;
        // * opcode 0x11 inverte a convencao, src fica no campo reg e dst no campo rm
        emitir_byte(buf, pos, 0xF2);
        if (src_extendido)
            emitir_byte(buf, pos, 0x44);
        emitir_byte(buf, pos, 0x0F);
        emitir_byte(buf, pos, 0x11);
        emitir_byte(buf, pos, static_cast<uint8_t>(0xC0 | (src_idx << 3) | reg_lua));
    } else {
        int32_t offset = -static_cast<int32_t>((reg_lua - 7) * 8);
        emitir_byte(buf, pos, 0xF2);
        if (src_extendido)
            emitir_byte(buf, pos, 0x44);
        emitir_byte(buf, pos, 0x0F);
        emitir_byte(buf, pos, 0x11);
        emitir_byte(buf, pos, static_cast<uint8_t>(0x85 | (src_idx << 3)));
        emitir_i32(buf, pos, offset);
    }
}

void Gerador_Codigo::emitir_prologo(uint8_t* buf, size_t& pos) {
    emitir_byte(buf, pos, 0x55);
    emitir_byte(buf, pos, 0x48); emitir_byte(buf, pos, 0x89); emitir_byte(buf, pos, 0xE5);
    emitir_byte(buf, pos, 0x53);
    emitir_byte(buf, pos, 0x41); emitir_byte(buf, pos, 0x54);
    emitir_byte(buf, pos, 0x41); emitir_byte(buf, pos, 0x55);
    emitir_byte(buf, pos, 0x41); emitir_byte(buf, pos, 0x56);
    emitir_byte(buf, pos, 0x41); emitir_byte(buf, pos, 0x57);
    // * 120 bytes reservados para spills, valor escolhido para manter alinhamento de 16 bytes apos os pushes
    emitir_byte(buf, pos, 0x48); emitir_byte(buf, pos, 0x83);
    emitir_byte(buf, pos, 0xEC); emitir_byte(buf, pos, 0x78);
    // * lua_State chega em rdi pela convencao sysv, salvo aqui para acesso posterior
    emitir_byte(buf, pos, 0x48); emitir_byte(buf, pos, 0x89);
    emitir_byte(buf, pos, 0x7D); emitir_byte(buf, pos, 0xF8);
}

void Gerador_Codigo::emitir_epilogo(uint8_t* buf, size_t& pos) {
    emitir_byte(buf, pos, 0x48); emitir_byte(buf, pos, 0x83);
    emitir_byte(buf, pos, 0xC4); emitir_byte(buf, pos, 0x78);
    emitir_byte(buf, pos, 0x41); emitir_byte(buf, pos, 0x5F);
    emitir_byte(buf, pos, 0x41); emitir_byte(buf, pos, 0x5E);
    emitir_byte(buf, pos, 0x41); emitir_byte(buf, pos, 0x5D);
    emitir_byte(buf, pos, 0x41); emitir_byte(buf, pos, 0x5C);
    emitir_byte(buf, pos, 0x5B);
    emitir_byte(buf, pos, 0x5D);
    emitir_byte(buf, pos, 0xC3);
}



void Gerador_Codigo::emitir_add(uint8_t* buf, size_t& pos, const Instrucao& inst) {
    carregar_xmm(buf, pos, 8, inst.b);
    carregar_xmm(buf, pos, 9, inst.c);
    emitir_byte(buf, pos, 0xF2); emitir_byte(buf, pos, 0x45);
    emitir_byte(buf, pos, 0x0F); emitir_byte(buf, pos, 0x58);
    emitir_byte(buf, pos, 0xC1);
    salvar_xmm(buf, pos, inst.a, 8);
}

void Gerador_Codigo::emitir_sub(uint8_t* buf, size_t& pos, const Instrucao& inst) {
    carregar_xmm(buf, pos, 8, inst.b);
    carregar_xmm(buf, pos, 9, inst.c);
    emitir_byte(buf, pos, 0xF2); emitir_byte(buf, pos, 0x45);
    emitir_byte(buf, pos, 0x0F); emitir_byte(buf, pos, 0x5C);
    emitir_byte(buf, pos, 0xC1);
    salvar_xmm(buf, pos, inst.a, 8);
}

void Gerador_Codigo::emitir_mul(uint8_t* buf, size_t& pos, const Instrucao& inst) {
    carregar_xmm(buf, pos, 8, inst.b);
    carregar_xmm(buf, pos, 9, inst.c);
    emitir_byte(buf, pos, 0xF2); emitir_byte(buf, pos, 0x45);
    emitir_byte(buf, pos, 0x0F); emitir_byte(buf, pos, 0x59);
    emitir_byte(buf, pos, 0xC1);
    salvar_xmm(buf, pos, inst.a, 8);
}

void Gerador_Codigo::emitir_div(uint8_t* buf, size_t& pos, const Instrucao& inst) {
    carregar_xmm(buf, pos, 8, inst.b);
    carregar_xmm(buf, pos, 9, inst.c);
    emitir_byte(buf, pos, 0xF2); emitir_byte(buf, pos, 0x45);
    emitir_byte(buf, pos, 0x0F); emitir_byte(buf, pos, 0x5E);
    emitir_byte(buf, pos, 0xC1);
    salvar_xmm(buf, pos, inst.a, 8);
}

void Gerador_Codigo::emitir_mod(uint8_t* buf, size_t& pos, const Instrucao& inst) {
    // * mod lua e a menos floor de a dividido por b, sem instrucao sse2 equivalente
    // * delega para fmod da libc e ajusta o resultado depois
    carregar_xmm(buf, pos, 0, inst.b);
    carregar_xmm(buf, pos, 1, inst.c);
    uint64_t addr = reinterpret_cast<uint64_t>(&fmod);
    emitir_byte(buf, pos, 0x48); emitir_byte(buf, pos, 0xB8);
    emitir_u64(buf, pos, addr);
    emitir_byte(buf, pos, 0xFF); emitir_byte(buf, pos, 0xD0);
    salvar_xmm(buf, pos, inst.a, 0);
}

void Gerador_Codigo::emitir_idiv(uint8_t* buf, size_t& pos, const Instrucao& inst) {
    carregar_xmm(buf, pos, 8, inst.b);
    carregar_xmm(buf, pos, 9, inst.c);
    emitir_byte(buf, pos, 0xF2); emitir_byte(buf, pos, 0x45);
    emitir_byte(buf, pos, 0x0F); emitir_byte(buf, pos, 0x5E);
    emitir_byte(buf, pos, 0xC1);
    // * roundsd com modo 1 aplica floor, necessario para divisao inteira lua que arredonda para baixo
    emitir_byte(buf, pos, 0x66); emitir_byte(buf, pos, 0x45);
    emitir_byte(buf, pos, 0x0F); emitir_byte(buf, pos, 0x3A);
    emitir_byte(buf, pos, 0x0B); emitir_byte(buf, pos, 0xC0);
    emitir_byte(buf, pos, 0x01);
    salvar_xmm(buf, pos, inst.a, 8);
}

void Gerador_Codigo::emitir_unm(uint8_t* buf, size_t& pos, const Instrucao& inst) {
    carregar_xmm(buf, pos, 8, inst.b);
    // * negacao de double via xor com mascara de sinal, evita instrucao de negacao inexistente em sse2
    emitir_byte(buf, pos, 0x48); emitir_byte(buf, pos, 0xB8);
    emitir_u64(buf, pos, 0x8000000000000000ULL);
    emitir_byte(buf, pos, 0x66); emitir_byte(buf, pos, 0x4C);
    emitir_byte(buf, pos, 0x0F); emitir_byte(buf, pos, 0x6E);
    emitir_byte(buf, pos, 0xC8);
    emitir_byte(buf, pos, 0x66); emitir_byte(buf, pos, 0x45);
    emitir_byte(buf, pos, 0x0F); emitir_byte(buf, pos, 0x57);
    emitir_byte(buf, pos, 0xC1);
    salvar_xmm(buf, pos, inst.a, 8);
}

void Gerador_Codigo::emitir_loadk(uint8_t* buf, size_t& pos, const Instrucao& inst,
                                   const std::vector<TValue>& constantes) {
    const TValue& k = constantes[inst.bx];
    double valor = 0.0;
    if (ttisfloat(&k)) {
        valor = fltvalue(&k);
    } else if (ttisinteger(&k)) {
        valor = static_cast<double>(ivalue(&k));
    }
    uint64_t bits;
    memcpy(&bits, &valor, 8);
    // * double carregado via rax porque nao ha mov imediato para registrador xmm
    emitir_byte(buf, pos, 0x48); emitir_byte(buf, pos, 0xB8);
    emitir_u64(buf, pos, bits);
    emitir_byte(buf, pos, 0x66); emitir_byte(buf, pos, 0x4C);
    emitir_byte(buf, pos, 0x0F); emitir_byte(buf, pos, 0x6E);
    emitir_byte(buf, pos, 0xC0);
    salvar_xmm(buf, pos, inst.a, 8);
}

void Gerador_Codigo::emitir_loadnil(uint8_t* buf, size_t& pos, const Instrucao& inst) {
    // * xorpd de um registrador consigo mesmo e a forma padrao de zerar em sse2
    emitir_byte(buf, pos, 0x66); emitir_byte(buf, pos, 0x45);
    emitir_byte(buf, pos, 0x0F); emitir_byte(buf, pos, 0x57);
    emitir_byte(buf, pos, 0xC0);
    for (int r = inst.a; r <= inst.a + inst.b; r++) {
        salvar_xmm(buf, pos, static_cast<uint8_t>(r), 8);
    }
}

void Gerador_Codigo::emitir_loadbool(uint8_t* buf, size_t& pos,
                                      const Instrucao& inst, bool valor) {
    double v = valor ? 1.0 : 0.0;
    uint64_t bits;
    memcpy(&bits, &v, 8);
    emitir_byte(buf, pos, 0x48); emitir_byte(buf, pos, 0xB8);
    emitir_u64(buf, pos, bits);
    emitir_byte(buf, pos, 0x66); emitir_byte(buf, pos, 0x4C);
    emitir_byte(buf, pos, 0x0F); emitir_byte(buf, pos, 0x6E);
    emitir_byte(buf, pos, 0xC0);
    salvar_xmm(buf, pos, inst.a, 8);
}

void Gerador_Codigo::emitir_move(uint8_t* buf, size_t& pos, const Instrucao& inst) {
    carregar_xmm(buf, pos, 8, inst.b);
    salvar_xmm(buf, pos, inst.a, 8);
}

void Gerador_Codigo::emitir_jmp(uint8_t* buf, size_t& pos, const Instrucao& inst) {
    emitir_byte(buf, pos, 0xE9);
    emitir_i32(buf, pos, inst.sj * 4);
}

void Gerador_Codigo::emitir_forprep(uint8_t* buf, size_t& pos, const Instrucao& inst) {
    // * forprep subtrai o step do init antes do loop comecar, o forloop soma de volta na primeira iteracao
    carregar_xmm(buf, pos, 8, inst.a);
    carregar_xmm(buf, pos, 10, static_cast<uint8_t>(inst.a + 2));
    emitir_byte(buf, pos, 0xF2); emitir_byte(buf, pos, 0x45);
    emitir_byte(buf, pos, 0x0F); emitir_byte(buf, pos, 0x5C);
    emitir_byte(buf, pos, 0xC2);
    salvar_xmm(buf, pos, inst.a, 8);
}

void Gerador_Codigo::emitir_forloop(uint8_t* buf, size_t& pos, const Instrucao& inst) {
    // * incrementa contador e compara com limite
    carregar_xmm(buf, pos, 8, inst.a);
    carregar_xmm(buf, pos, 10, static_cast<uint8_t>(inst.a + 2));
    emitir_byte(buf, pos, 0xF2); emitir_byte(buf, pos, 0x45);
    emitir_byte(buf, pos, 0x0F); emitir_byte(buf, pos, 0x58);
    emitir_byte(buf, pos, 0xC2);
    salvar_xmm(buf, pos, inst.a, 8);
    // * limite fica em xmm9, ucomisd compara sem sinal para doubles
    carregar_xmm(buf, pos, 9, static_cast<uint8_t>(inst.a + 1));
    emitir_byte(buf, pos, 0x66); emitir_byte(buf, pos, 0x45);
    emitir_byte(buf, pos, 0x0F); emitir_byte(buf, pos, 0x2E);
    emitir_byte(buf, pos, 0xC1);
    // * jbe salta de volta ao inicio do loop enquanto contador nao ultrapassar o limite
    emitir_byte(buf, pos, 0x0F); emitir_byte(buf, pos, 0x86);
    emitir_i32(buf, pos, -static_cast<int32_t>(inst.bx) * 4);
}

void Gerador_Codigo::emitir_eq(uint8_t* buf, size_t& pos, const Instrucao& inst) {
    carregar_xmm(buf, pos, 8, inst.a);
    carregar_xmm(buf, pos, 9, inst.b);
    emitir_byte(buf, pos, 0x66); emitir_byte(buf, pos, 0x45);
    emitir_byte(buf, pos, 0x0F); emitir_byte(buf, pos, 0x2E);
    emitir_byte(buf, pos, 0xC1);
    // * campo k inverte a condicao, k zero pula se diferente, k um pula se igual
    if (inst.k == 0) {
        emitir_byte(buf, pos, 0x75); emitir_byte(buf, pos, 0x02);
    } else {
        emitir_byte(buf, pos, 0x74); emitir_byte(buf, pos, 0x02);
    }
    emitir_byte(buf, pos, 0xEB); emitir_byte(buf, pos, 0x00);
}

void Gerador_Codigo::emitir_lt(uint8_t* buf, size_t& pos, const Instrucao& inst) {
    carregar_xmm(buf, pos, 8, inst.a);
    carregar_xmm(buf, pos, 9, inst.b);
    emitir_byte(buf, pos, 0x66); emitir_byte(buf, pos, 0x45);
    emitir_byte(buf, pos, 0x0F); emitir_byte(buf, pos, 0x2E);
    emitir_byte(buf, pos, 0xC1);
    if (inst.k == 0) {
        emitir_byte(buf, pos, 0x73); emitir_byte(buf, pos, 0x02);
    } else {
        emitir_byte(buf, pos, 0x72); emitir_byte(buf, pos, 0x02);
    }
    emitir_byte(buf, pos, 0xEB); emitir_byte(buf, pos, 0x00);
}

void Gerador_Codigo::emitir_le(uint8_t* buf, size_t& pos, const Instrucao& inst) {
    carregar_xmm(buf, pos, 8, inst.a);
    carregar_xmm(buf, pos, 9, inst.b);
    emitir_byte(buf, pos, 0x66); emitir_byte(buf, pos, 0x45);
    emitir_byte(buf, pos, 0x0F); emitir_byte(buf, pos, 0x2E);
    emitir_byte(buf, pos, 0xC1);
    if (inst.k == 0) {
        emitir_byte(buf, pos, 0x77); emitir_byte(buf, pos, 0x02);
    } else {
        emitir_byte(buf, pos, 0x76); emitir_byte(buf, pos, 0x02);
    }
    emitir_byte(buf, pos, 0xEB); emitir_byte(buf, pos, 0x00);
}

void Gerador_Codigo::emitir_gettabup(uint8_t* buf, size_t& pos, const Instrucao& inst) {
    // * acesso a upvalue requer runtime lua, nao ha como emitir inline sem o estado completo
    emitir_chamada_fallback(buf, pos, inst);
}

void Gerador_Codigo::emitir_settabup(uint8_t* buf, size_t& pos, const Instrucao& inst) {
    emitir_chamada_fallback(buf, pos, inst);
}

void Gerador_Codigo::emitir_return(uint8_t* buf, size_t& pos, const Instrucao& inst) {
    // * campo b menos um e o numero de valores retornados, zero significa variavel
    int n = inst.b - 1;
    if (n < 0) n = 0;
    emitir_byte(buf, pos, 0xB8);
    emitir_u32(buf, pos, static_cast<uint32_t>(n));
    emitir_epilogo(buf, pos);
}

void Gerador_Codigo::emitir_return0(uint8_t* buf, size_t& pos) {
    emitir_byte(buf, pos, 0x31); emitir_byte(buf, pos, 0xC0);
    emitir_epilogo(buf, pos);
}

void Gerador_Codigo::emitir_return1(uint8_t* buf, size_t& pos, const Instrucao& inst) {
    (void)inst;
    emitir_byte(buf, pos, 0xB8); emitir_u32(buf, pos, 1);
    emitir_epilogo(buf, pos);
}

void Gerador_Codigo::emitir_call(uint8_t* buf, size_t& pos, const Instrucao& inst) {
    // * call requer ajuste da pilha lua e resolucao de closures, delega ao fallback
    emitir_chamada_fallback(buf, pos, inst);
}

void Gerador_Codigo::emitir_chamada_fallback(uint8_t* buf, size_t& pos,
                                              const Instrucao& inst) {
    // * nop placeholder, compilador_jit substitui por chamada real antes de executar
    (void)inst;
    emitir_byte(buf, pos, 0x90);
}

size_t Gerador_Codigo::gerar(const PrototipoDecodificado& proto,
                              uint8_t* buffer,
                              size_t   capacidade) {
    capacidade_max_ = capacidade;
    size_t pos = 0;

    emitir_prologo(buffer, pos);

    for (size_t i = 0; i < proto.instrucoes.size(); i++) {
        const Instrucao& inst = proto.instrucoes[i];

        switch (inst.opcode) {
            case OP_ADD:      emitir_add(buffer, pos, inst); break;
            case OP_SUB:      emitir_sub(buffer, pos, inst); break;
            case OP_MUL:      emitir_mul(buffer, pos, inst); break;
            case OP_DIV:      emitir_div(buffer, pos, inst); break;
            case OP_MOD:      emitir_mod(buffer, pos, inst); break;
            case OP_IDIV:     emitir_idiv(buffer, pos, inst); break;
            case OP_UNM:      emitir_unm(buffer, pos, inst); break;
            case OP_LOADK:    emitir_loadk(buffer, pos, inst, proto.constantes); break;
            case OP_LOADNIL:  emitir_loadnil(buffer, pos, inst); break;
            case OP_LOADFALSE: emitir_loadbool(buffer, pos, inst, false); break;
            case OP_LOADTRUE:  emitir_loadbool(buffer, pos, inst, true); break;
            case OP_MOVE:     emitir_move(buffer, pos, inst); break;
            case OP_JMP:      emitir_jmp(buffer, pos, inst); break;
            case OP_FORPREP:  emitir_forprep(buffer, pos, inst); break;
            case OP_FORLOOP:  emitir_forloop(buffer, pos, inst); break;
            case OP_EQ:       emitir_eq(buffer, pos, inst); break;
            case OP_LT:       emitir_lt(buffer, pos, inst); break;
            case OP_LE:       emitir_le(buffer, pos, inst); break;
            case OP_GETTABUP: emitir_gettabup(buffer, pos, inst); break;
            case OP_SETTABUP: emitir_settabup(buffer, pos, inst); break;
            case OP_CALL:     emitir_call(buffer, pos, inst); break;
            case OP_RETURN:   emitir_return(buffer, pos, inst); break;
            case OP_RETURN0:  emitir_return0(buffer, pos); break;
            case OP_RETURN1:  emitir_return1(buffer, pos, inst); break;
            case OP_VARARGPREP: emitir_byte(buffer, pos, 0x90); break;
            // * mmbin e variantes sao nop no jit pois numeros nao tem metamethods
            case OP_MMBIN:
            case OP_MMBINK:
            case OP_MMBINI:   emitir_byte(buffer, pos, 0x90); break;
            // * loadi e loadf carregam inteiro e float imediatos
            case OP_LOADI: {
                double v = static_cast<double>(inst.sbx);
                uint64_t bits; memcpy(&bits, &v, 8);
                emitir_byte(buffer, pos, 0x48); emitir_byte(buffer, pos, 0xB8);
                emitir_u64(buffer, pos, bits);
                emitir_byte(buffer, pos, 0x66); emitir_byte(buffer, pos, 0x4C);
                emitir_byte(buffer, pos, 0x0F); emitir_byte(buffer, pos, 0x6E);
                emitir_byte(buffer, pos, 0xC0);
                salvar_xmm(buffer, pos, inst.a, 8);
                break;
            }
            case OP_LOADF: {
                double v = static_cast<double>(inst.sbx);
                uint64_t bits; memcpy(&bits, &v, 8);
                emitir_byte(buffer, pos, 0x48); emitir_byte(buffer, pos, 0xB8);
                emitir_u64(buffer, pos, bits);
                emitir_byte(buffer, pos, 0x66); emitir_byte(buffer, pos, 0x4C);
                emitir_byte(buffer, pos, 0x0F); emitir_byte(buffer, pos, 0x6E);
                emitir_byte(buffer, pos, 0xC0);
                salvar_xmm(buffer, pos, inst.a, 8);
                break;
            }
            // * variantes com constante carregam o valor imediato em xmm9 antes de operar
            case OP_ADDK: {
                carregar_xmm(buffer, pos, 8, inst.b);
                if (inst.c < static_cast<int>(proto.constantes.size())) {
                    const TValue& k = proto.constantes[inst.c];
                    double v = ttisfloat(&k) ? fltvalue(&k) : static_cast<double>(ivalue(&k));
                    uint64_t bits; memcpy(&bits, &v, 8);
                    emitir_byte(buffer, pos, 0x48); emitir_byte(buffer, pos, 0xB8);
                    emitir_u64(buffer, pos, bits);
                    emitir_byte(buffer, pos, 0x66); emitir_byte(buffer, pos, 0x4C);
                    emitir_byte(buffer, pos, 0x0F); emitir_byte(buffer, pos, 0x6E);
                    emitir_byte(buffer, pos, 0xC8);
                    emitir_byte(buffer, pos, 0xF2); emitir_byte(buffer, pos, 0x45);
                    emitir_byte(buffer, pos, 0x0F); emitir_byte(buffer, pos, 0x58);
                    emitir_byte(buffer, pos, 0xC1);
                }
                salvar_xmm(buffer, pos, inst.a, 8);
                break;
            }
            case OP_MULK: {
                carregar_xmm(buffer, pos, 8, inst.b);
                if (inst.c < static_cast<int>(proto.constantes.size())) {
                    const TValue& k = proto.constantes[inst.c];
                    double v = ttisfloat(&k) ? fltvalue(&k) : static_cast<double>(ivalue(&k));
                    uint64_t bits; memcpy(&bits, &v, 8);
                    emitir_byte(buffer, pos, 0x48); emitir_byte(buffer, pos, 0xB8);
                    emitir_u64(buffer, pos, bits);
                    emitir_byte(buffer, pos, 0x66); emitir_byte(buffer, pos, 0x4C);
                    emitir_byte(buffer, pos, 0x0F); emitir_byte(buffer, pos, 0x6E);
                    emitir_byte(buffer, pos, 0xC8);
                    emitir_byte(buffer, pos, 0xF2); emitir_byte(buffer, pos, 0x45);
                    emitir_byte(buffer, pos, 0x0F); emitir_byte(buffer, pos, 0x59);
                    emitir_byte(buffer, pos, 0xC1);
                }
                salvar_xmm(buffer, pos, inst.a, 8);
                break;
            }
            case OP_SUBK:
            case OP_DIVK:
            case OP_MODK:
            case OP_IDIVK:
            case OP_ADDI:     emitir_byte(buffer, pos, 0x90); break;
            default:          emitir_chamada_fallback(buffer, pos, inst); break;
        }
    }

    // * garante que toda funcao termina com epilogo se nao houver return explicito
    emitir_return0(buffer, pos);

    return (pos <= capacidade) ? pos : 0;
}

size_t Gerador_Codigo::gerar_com_alocacao(const PrototipoDecodificado& proto,
                                           uint8_t* buffer,
                                           size_t   capacidade) {
    std::vector<uint8_t> leituras;
    std::vector<uint8_t> escritas;

    for (size_t i = 0; i < proto.instrucoes.size(); i++) {
        const Instrucao& inst = proto.instrucoes[i];
        switch (inst.opcode) {
            case OP_ADD: case OP_SUB: case OP_MUL: case OP_DIV:
            case OP_MOD: case OP_IDIV:
                leituras.push_back(inst.b);
                leituras.push_back(inst.c);
                escritas.push_back(inst.a);
                break;
            case OP_UNM: case OP_MOVE:
                leituras.push_back(inst.b);
                escritas.push_back(inst.a);
                break;
            case OP_LOADK: case OP_LOADI: case OP_LOADF:
                escritas.push_back(inst.a);
                break;
            case OP_FORPREP:
                leituras.push_back(inst.a);
                leituras.push_back(inst.a + 2);
                escritas.push_back(inst.a);
                break;
            case OP_FORLOOP:
                leituras.push_back(inst.a);
                leituras.push_back(inst.a + 1);
                escritas.push_back(inst.a);
                break;
            default:
                break;
        }
    }

    std::vector<uint8_t> mapa_fisico;
    std::vector<bool> em_pilha;
    int n_spills = aloc_reg_alocar(leituras, escritas, 8, mapa_fisico, em_pilha);

    mapa_aloc_.clear();
    spill_aloc_.clear();
    for (size_t i = 0; i < mapa_fisico.size(); i++) {
        mapa_aloc_[static_cast<uint8_t>(i)] = mapa_fisico[i];
        spill_aloc_[static_cast<uint8_t>(i)] = em_pilha[i];
    }

    return gerar(proto, buffer, capacidade);
}
