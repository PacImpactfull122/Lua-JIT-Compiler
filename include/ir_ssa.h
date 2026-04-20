#pragma once

#include <cstdint>
#include <unordered_map>
#include <vector>

// * TipoEstatico e MapaTipos definidos aqui para auto-suficiencia do header
// * serao movidos para inferidor_tipos.h na tarefa 2.1 e incluidos via #include
enum class TipoEstatico : uint8_t {
    Float,
    Int64,
    Dinamico,
};

// * mapa de id de IR_Val para o tipo inferido
using MapaTipos = std::unordered_map<uint32_t, TipoEstatico>;

// * cada IR_Val e definido exatamente uma vez, invariante SSA
struct IR_Val {
    uint32_t     id;
    TipoEstatico tipo;
};

enum class IR_Op : uint8_t {
    // aritmetica
    Add, Sub, Mul, Div, Mod, IDiv, Pow, Unm,
    // bitwise
    BAnd, BOr, BXor, BNot, Shl, Shr,
    // controle
    Jmp, BranchSe, Retorno,
    // memoria
    CarregarConst, CarregarReg, SalvarReg,
    CarregarTabela, SalvarTabela,
    // SSA
    Phi,
    // side exit
    SideExit,
    // chamada
    Chamar, ChamarInline,
    // vetorial
    VAdd, VMul, VReducao, VBinario,
};

struct IR_Instr {
    IR_Op    op;
    IR_Val   dst;
    IR_Val   src[3];
    uint64_t imm;      // * constante imediata, valida conforme op
    uint32_t id_exit;  // * valido apenas quando op == SideExit
};

struct IR_Bloco {
    uint32_t              id;
    std::vector<IR_Instr> instrs;
    uint32_t              succ[2];  // * ate 2 sucessores no CFG
    uint32_t              n_succ;
};

struct IR_Func {
    std::vector<IR_Bloco> blocos;
    uint32_t              bloco_entrada;
    uint32_t              proximo_val_id;
    MapaTipos             tipos;
};
