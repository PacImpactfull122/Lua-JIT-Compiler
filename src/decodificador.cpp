#include "decodificador.h"

extern "C" {
#include "lopcodes.h"
#include "lua.h"
}

// * opcodes do subconjunto suportado pelo jit
// * varargprep e emitido pelo compilador lua 5.4 no inicio de toda funcao
// * mmbin, mmbink, mmbini sao emitidos apos toda operacao aritmetica para suporte a metamethods
// * loadi, loadf, addk, subk, mulk, divk, modk, idivk sao variantes otimizadas do compilador
static const uint8_t OPCODES_SUPORTADOS[] = {
    OP_MOVE, OP_LOADK, OP_LOADNIL, OP_LOADFALSE, OP_LOADTRUE,
    OP_LOADI, OP_LOADF,
    OP_GETTABUP, OP_SETTABUP,
    OP_ADD, OP_SUB, OP_MUL, OP_DIV, OP_MOD, OP_IDIV, OP_UNM,
    OP_ADDK, OP_SUBK, OP_MULK, OP_DIVK, OP_MODK, OP_IDIVK,
    OP_ADDI,
    OP_MMBIN, OP_MMBINK, OP_MMBINI,
    OP_EQ, OP_LT, OP_LE,
    OP_JMP, OP_FORPREP, OP_FORLOOP,
    OP_CALL, OP_RETURN, OP_RETURN0, OP_RETURN1,
    OP_VARARGPREP,
};

bool Decodificador::opcode_suportado(uint8_t op) const {
    for (uint8_t s : OPCODES_SUPORTADOS) {
        if (s == op) return true;
    }
    return false;
}

ErroDecodificacao Decodificador::validar_operandos(const Instrucao& inst,
                                                    int n_constantes,
                                                    int n_registradores) const {
    (void)n_registradores;
    if (inst.opcode == OP_LOADK) {
        if (inst.bx < 0 || inst.bx >= n_constantes)
            return ErroDecodificacao::IndiceForaDosLimites;
    }
    if (inst.opcode == OP_GETTABUP || inst.opcode == OP_SETTABUP) {
        if (inst.c >= static_cast<uint8_t>(n_constantes))
            return ErroDecodificacao::IndiceForaDosLimites;
    }
    return ErroDecodificacao::Nenhum;
}

ResultadoDecodificacao Decodificador::decodificar(const Proto* proto) const {
    if (proto == nullptr)
        return {std::nullopt, ErroDecodificacao::PrototipoVazio};

    // * versao do bytecode esta no campo source do proto pai, mas a versao
    // * do formato e verificada pelo lundump ao carregar, aqui checamos
    // * via LUAC_VERSION que deve ser 0x54 para lua 5.4
    // * nao ha campo de versao direto no Proto, a verificacao e feita
    // * pelo loader antes de chegar aqui, mas mantemos a guarda por contrato
    if (proto->sizecode == 0)
        return {std::nullopt, ErroDecodificacao::PrototipoVazio};

    PrototipoDecodificado resultado;
    resultado.n_registradores = proto->maxstacksize;
    resultado.tem_opcodes_nao_suportados = false;
    resultado.primeiro_opcode_nao_suportado = -1;

    for (int i = 0; i < proto->sizek; i++) {
        resultado.constantes.push_back(proto->k[i]);
    }

    for (int i = 0; i < proto->sizecode; i++) {
        Instruction raw = proto->code[i];
        uint8_t op = GET_OPCODE(raw);

        if (op >= NUM_OPCODES)
            return {std::nullopt, ErroDecodificacao::OpcodeInvalido};

        Instrucao inst{};
        inst.opcode = op;
        inst.a      = GETARG_A(raw);
        inst.k      = static_cast<uint8_t>(GETARG_k(raw));

        // * campos b e c so existem em formato iABC
        OpMode modo = getOpMode(static_cast<OpCode>(op));
        if (modo == iABC) {
            inst.b  = GETARG_B(raw);
            inst.c  = GETARG_C(raw);
            inst.bx = 0;
            inst.sbx = 0;
            inst.sj  = 0;
        } else if (modo == iABx) {
            inst.bx  = GETARG_Bx(raw);
            inst.b   = 0;
            inst.c   = 0;
            inst.sbx = 0;
            inst.sj  = 0;
        } else if (modo == iAsBx) {
            inst.sbx = GETARG_sBx(raw);
            inst.bx  = inst.sbx;
            inst.b   = 0;
            inst.c   = 0;
            inst.sj  = 0;
        } else if (modo == isJ) {
            inst.sj  = GETARG_sJ(raw);
            inst.b   = 0;
            inst.c   = 0;
            inst.bx  = 0;
            inst.sbx = 0;
        } else {
            inst.b = inst.c = 0;
            inst.bx = inst.sbx = inst.sj = 0;
        }

        ErroDecodificacao erro_op = validar_operandos(inst, proto->sizek, proto->maxstacksize);
        if (erro_op != ErroDecodificacao::Nenhum)
            return {std::nullopt, erro_op};

        if (!opcode_suportado(op) && !resultado.tem_opcodes_nao_suportados) {
            resultado.tem_opcodes_nao_suportados = true;
            resultado.primeiro_opcode_nao_suportado = op;
        }

        resultado.instrucoes.push_back(inst);
    }

    return {resultado, ErroDecodificacao::Nenhum};
}
