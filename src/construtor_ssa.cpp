#include "construtor_ssa.h"

#include <algorithm>
#include <cassert>
#include <limits>
#include <unordered_map>
#include <unordered_set>

// * mapeamento de opcode Lua para IR_Op, cobre apenas opcodes aritmeticos e de controle basicos
static IR_Op opcode_para_ir(uint8_t opcode) {
    // * opcodes Lua 5.4 relevantes para construcao basica da IR
    switch (opcode) {
        case OP_ADD:    return IR_Op::Add;
        case OP_SUB:    return IR_Op::Sub;
        case OP_MUL:    return IR_Op::Mul;
        case OP_DIV:    return IR_Op::Div;
        case OP_MOD:    return IR_Op::Mod;
        case OP_IDIV:   return IR_Op::IDiv;
        case OP_POW:    return IR_Op::Pow;
        case OP_UNM:    return IR_Op::Unm;
        case OP_BAND:   return IR_Op::BAnd;
        case OP_BOR:    return IR_Op::BOr;
        case OP_BXOR:   return IR_Op::BXor;
        case OP_BNOT:   return IR_Op::BNot;
        case OP_SHL:    return IR_Op::Shl;
        case OP_SHR:    return IR_Op::Shr;
        case OP_JMP:    return IR_Op::Jmp;
        case OP_RETURN:
        case OP_RETURN0:
        case OP_RETURN1: return IR_Op::Retorno;
        case OP_LOADK:
        case OP_LOADKX:  return IR_Op::CarregarConst;
        case OP_MOVE:    return IR_Op::CarregarReg;
        case OP_CALL:
        case OP_TAILCALL: return IR_Op::Chamar;
        case OP_GETTABUP:
        case OP_GETTABLE:
        case OP_GETI:
        case OP_GETFIELD: return IR_Op::CarregarTabela;
        case OP_SETTABUP:
        case OP_SETTABLE:
        case OP_SETI:
        case OP_SETFIELD: return IR_Op::SalvarTabela;
        default:          return IR_Op::CarregarConst; // * fallback conservador
    }
}

// * retorna true se o opcode encerra um bloco basico
static bool encerra_bloco(uint8_t opcode) {
    switch (opcode) {
        case OP_JMP:
        case OP_FORLOOP:
        case OP_FORPREP:
        case OP_TFORLOOP:
        case OP_TFORPREP:
        case OP_RETURN:
        case OP_RETURN0:
        case OP_RETURN1:
        case OP_EQ:
        case OP_LT:
        case OP_LE:
        case OP_EQK:
        case OP_EQI:
        case OP_LTI:
        case OP_LEI:
        case OP_GTI:
        case OP_GEI:
        case OP_TEST:
        case OP_TESTSET:
            return true;
        default:
            return false;
    }
}

// * retorna true se o opcode e um desvio condicional com dois sucessores
static bool desvio_condicional(uint8_t opcode) {
    switch (opcode) {
        case OP_EQ:
        case OP_LT:
        case OP_LE:
        case OP_EQK:
        case OP_EQI:
        case OP_LTI:
        case OP_LEI:
        case OP_GTI:
        case OP_GEI:
        case OP_TEST:
        case OP_TESTSET:
        case OP_FORLOOP:
        case OP_TFORLOOP:
            return true;
        default:
            return false;
    }
}

std::vector<std::unordered_set<uint32_t>>
Construtor_SSA::montar_blocos(IR_Func& func, const PrototipoDecodificado& proto) {
    const auto& instrs = proto.instrucoes;
    const int   n      = static_cast<int>(instrs.size());

    if (n == 0) return {};

    // * identifica lideres de blocos basicos
    std::vector<bool> lider(n, false);
    lider[0] = true;

    for (int i = 0; i < n; ++i) {
        uint8_t op = instrs[i].opcode;
        if (encerra_bloco(op)) {
            // * instrucao seguinte e lider
            if (i + 1 < n) lider[i + 1] = true;

            // * alvo do desvio e lider
            if (op == OP_JMP || op == OP_FORPREP || op == OP_TFORPREP) {
                int alvo = i + 1 + instrs[i].sj;
                if (alvo >= 0 && alvo < n) lider[alvo] = true;
            } else if (desvio_condicional(op)) {
                // * instrucao seguinte ao skip (i+2) e lider
                if (i + 2 < n) lider[i + 2] = true;
            } else if (op == OP_FORLOOP || op == OP_TFORLOOP) {
                int alvo = i + 1 + instrs[i].sj;
                if (alvo >= 0 && alvo < n) lider[alvo] = true;
            }
        }
    }

    // * mapeia indice de instrucao para id do bloco
    std::vector<uint32_t> instr_para_bloco(n, 0);
    uint32_t id_bloco = 0;
    for (int i = 0; i < n; ++i) {
        if (lider[i]) {
            if (i > 0) ++id_bloco;
            IR_Bloco bloco;
            bloco.id     = id_bloco;
            bloco.n_succ = 0;
            bloco.succ[0] = 0;
            bloco.succ[1] = 0;
            func.blocos.push_back(std::move(bloco));
        }
        instr_para_bloco[i] = id_bloco;
    }

    // * preenche instrucoes em cada bloco
    id_bloco = 0;
    for (int i = 0; i < n; ++i) {
        if (lider[i] && i > 0) ++id_bloco;

        const Instrucao& inst = instrs[i];
        IR_Instr ir{};
        ir.op      = opcode_para_ir(inst.opcode);
        ir.dst.id  = func.proximo_val_id++;
        ir.dst.tipo = TipoEstatico::Dinamico;
        ir.imm     = 0;
        ir.id_exit = 0;

        // * src[0] = registrador A, src[1] = B, src[2] = C quando aplicavel
        ir.src[0].id = inst.a;
        ir.src[1].id = inst.b;
        ir.src[2].id = inst.c;

        if (inst.opcode == OP_LOADK || inst.opcode == OP_LOADKX) {
            ir.imm = static_cast<uint64_t>(inst.bx);
        }

        func.blocos[id_bloco].instrs.push_back(ir);
    }

    // * calcula sucessores de cada bloco
    id_bloco = 0;
    for (int i = 0; i < n; ++i) {
        if (lider[i] && i > 0) ++id_bloco;

        uint8_t op = instrs[i].opcode;
        if (!encerra_bloco(op)) continue;

        IR_Bloco& bloco = func.blocos[id_bloco];

        if (op == OP_RETURN || op == OP_RETURN0 || op == OP_RETURN1) {
            bloco.n_succ = 0;
        } else if (op == OP_JMP || op == OP_FORPREP || op == OP_TFORPREP) {
            int alvo = i + 1 + instrs[i].sj;
            if (alvo >= 0 && alvo < n) {
                bloco.succ[0] = instr_para_bloco[alvo];
                bloco.n_succ  = 1;
            }
        } else if (desvio_condicional(op)) {
            // * falso: instrucao seguinte; verdadeiro: skip de uma instrucao
            if (i + 1 < n) {
                bloco.succ[0] = instr_para_bloco[i + 1];
                bloco.n_succ  = 1;
            }
            if (i + 2 < n) {
                bloco.succ[1] = instr_para_bloco[i + 2];
                bloco.n_succ  = 2;
            }
        } else if (op == OP_FORLOOP || op == OP_TFORLOOP) {
            int alvo = i + 1 + instrs[i].sj;
            if (i + 1 < n) {
                bloco.succ[0] = instr_para_bloco[i + 1];
                bloco.n_succ  = 1;
            }
            if (alvo >= 0 && alvo < n) {
                bloco.succ[1] = instr_para_bloco[alvo];
                bloco.n_succ  = 2;
            }
        }
    }

    // * monta lista de predecessores para uso posterior
    const uint32_t n_blocos = static_cast<uint32_t>(func.blocos.size());
    preds_.assign(n_blocos, {});
    for (uint32_t b = 0; b < n_blocos; ++b) {
        const IR_Bloco& bloco = func.blocos[b];
        for (uint32_t s = 0; s < bloco.n_succ; ++s) {
            uint32_t suc = bloco.succ[s];
            if (suc < n_blocos) preds_[suc].push_back(b);
        }
    }

    // * coleta registradores Lua definidos em cada bloco para insercao de phis
    // * registrador destino de cada instrucao e o campo a da instrucao original
    std::vector<std::unordered_set<uint32_t>> defs_reg(n_blocos);
    id_bloco = 0;
    for (int i = 0; i < n; ++i) {
        if (lider[i] && i > 0) ++id_bloco;
        uint8_t op = instrs[i].opcode;
        // * instrucoes que definem um registrador Lua no campo a
        bool define_reg = (op != OP_JMP && op != OP_RETURN && op != OP_RETURN0 &&
                           op != OP_RETURN1 && op != OP_SETTABUP && op != OP_SETTABLE &&
                           op != OP_SETI && op != OP_SETFIELD && op != OP_CALL &&
                           op != OP_TAILCALL && op != OP_EQ && op != OP_LT &&
                           op != OP_LE && op != OP_EQK && op != OP_EQI &&
                           op != OP_LTI && op != OP_LEI && op != OP_GTI &&
                           op != OP_GEI && op != OP_TEST && op != OP_TESTSET);
        if (define_reg) {
            defs_reg[id_bloco].insert(static_cast<uint32_t>(instrs[i].a));
        }
    }

    return defs_reg;
}

void Construtor_SSA::calcular_dominadores(
    IR_Func& func,
    const std::vector<std::unordered_set<uint32_t>>& defs_reg)
{
    // * algoritmo de Cooper: "A Simple, Fast Dominance Algorithm"
    const uint32_t n_blocos  = static_cast<uint32_t>(func.blocos.size());
    const uint32_t INDEFINIDO = std::numeric_limits<uint32_t>::max();

    if (n_blocos == 0) return;

    // * armazena dom_imediato como campo auxiliar via vetor local
    // * o resultado e usado apenas internamente nesta funcao para calcular fronteiras
    std::vector<uint32_t> dom_imediato(n_blocos, INDEFINIDO);
    dom_imediato[func.bloco_entrada] = func.bloco_entrada;

    // * ordem de pos-ordem reversa para convergencia rapida
    std::vector<uint32_t> rpo;
    rpo.reserve(n_blocos);
    {
        std::vector<bool>     visitado(n_blocos, false);
        std::vector<uint32_t> pilha;
        pilha.push_back(func.bloco_entrada);
        while (!pilha.empty()) {
            uint32_t b = pilha.back();
            if (!visitado[b]) {
                visitado[b] = true;
                const IR_Bloco& bloco = func.blocos[b];
                for (uint32_t s = 0; s < bloco.n_succ; ++s) {
                    uint32_t suc = bloco.succ[s];
                    if (suc < n_blocos && !visitado[suc]) {
                        pilha.push_back(suc);
                    }
                }
            } else {
                pilha.pop_back();
                rpo.push_back(b);
            }
        }
        std::reverse(rpo.begin(), rpo.end());
    }

    // * mapa de bloco para posicao na RPO para comparacao de dominadores
    std::vector<uint32_t> pos_rpo(n_blocos, INDEFINIDO);
    for (uint32_t i = 0; i < static_cast<uint32_t>(rpo.size()); ++i) {
        pos_rpo[rpo[i]] = i;
    }

    // * funcao de intersecao de dominadores (Cooper et al.)
    auto intersectar = [&](uint32_t b1, uint32_t b2) -> uint32_t {
        uint32_t f1 = b1;
        uint32_t f2 = b2;
        while (f1 != f2) {
            while (pos_rpo[f1] > pos_rpo[f2]) f1 = dom_imediato[f1];
            while (pos_rpo[f2] > pos_rpo[f1]) f2 = dom_imediato[f2];
        }
        return f1;
    };

    // * iteracao ate convergencia
    bool mudou = true;
    while (mudou) {
        mudou = false;
        for (uint32_t b : rpo) {
            if (b == func.bloco_entrada) continue;

            uint32_t novo_dom = INDEFINIDO;
            for (uint32_t pred : preds_[b]) {
                if (dom_imediato[pred] == INDEFINIDO) continue;
                if (novo_dom == INDEFINIDO) {
                    novo_dom = pred;
                } else {
                    novo_dom = intersectar(novo_dom, pred);
                }
            }

            if (novo_dom != dom_imediato[b]) {
                dom_imediato[b] = novo_dom;
                mudou = true;
            }
        }
    }

    // * persiste dom_imediato para uso em renomear_variaveis
    dom_imediato_ = dom_imediato;

    // * constroi arvore de dominadores (filhos de cada no)
    filhos_dom_.assign(n_blocos, {});
    for (uint32_t b = 0; b < n_blocos; ++b) {
        if (b == func.bloco_entrada) continue;
        uint32_t pai = dom_imediato_[b];
        if (pai != INDEFINIDO && pai < n_blocos) {
            filhos_dom_[pai].push_back(b);
        }
    }

    // * calcula fronteiras de dominancia e insere phis
    auto fronteiras = calcular_fronteiras(func, dom_imediato);
    inserir_phis(func, fronteiras, defs_reg, func.proximo_val_id);
}

std::unordered_map<uint32_t, std::unordered_set<uint32_t>>
Construtor_SSA::calcular_fronteiras(const IR_Func& func,
                                     const std::vector<uint32_t>& dom_imediato) {
    const uint32_t n_blocos  = static_cast<uint32_t>(func.blocos.size());
    const uint32_t INDEFINIDO = std::numeric_limits<uint32_t>::max();

    std::unordered_map<uint32_t, std::unordered_set<uint32_t>> fronteiras;

    // * definicao: DF(b) = { y | existe pred p de y tal que b domina p mas nao domina estritamente y }
    for (uint32_t b = 0; b < n_blocos; ++b) {
        if (preds_[b].size() < 2) continue; // * so blocos com 2+ predecessores tem fronteiras relevantes

        for (uint32_t pred : preds_[b]) {
            uint32_t corredor = pred;
            while (corredor != INDEFINIDO && corredor != dom_imediato[b]) {
                fronteiras[corredor].insert(b);
                if (corredor == dom_imediato[corredor]) break; // * chegou na raiz
                corredor = dom_imediato[corredor];
            }
        }
    }

    return fronteiras;
}

void Construtor_SSA::inserir_phi(IR_Bloco& bloco, uint32_t reg_lua, uint32_t& proximo_id) {
    for (const IR_Instr& instr : bloco.instrs) {
        if (instr.op == IR_Op::Phi && instr.src[0].id == reg_lua) return;
    }

    IR_Instr phi{};
    phi.op        = IR_Op::Phi;
    phi.dst.id    = proximo_id++;
    phi.dst.tipo  = TipoEstatico::Dinamico;
    // * src[0].id guarda o numero do registrador Lua original antes da renomeacao
    phi.src[0].id = reg_lua;
    phi.imm       = 0;
    phi.id_exit   = 0;

    bloco.instrs.insert(bloco.instrs.begin(), phi);
}

void Construtor_SSA::inserir_phis(
    IR_Func& func,
    const std::unordered_map<uint32_t, std::unordered_set<uint32_t>>& fronteiras,
    const std::vector<std::unordered_set<uint32_t>>& defs_reg,
    uint32_t& proximo_id)
{
    const uint32_t n_blocos = static_cast<uint32_t>(func.blocos.size());

    // * worklist: para cada bloco b e cada registrador Lua definido em b,
    // * propaga phi pelas fronteiras de dominancia
    for (uint32_t b = 0; b < n_blocos; ++b) {
        auto it = fronteiras.find(b);
        if (it == fronteiras.end()) continue;

        for (uint32_t y : it->second) {
            if (y >= n_blocos) continue;
            for (uint32_t reg_lua : defs_reg[b]) {
                inserir_phi(func.blocos[y], reg_lua, proximo_id);
            }
        }
    }
}

// * algoritmo de Cytron: renomeacao recursiva por bloco na arvore de dominadores
void Construtor_SSA::renomear_bloco(IR_Func& func,
                                     uint32_t id_bloco,
                                     std::vector<std::vector<uint32_t>>& pilhas,
                                     std::vector<uint32_t>& contadores)
{
    IR_Bloco& bloco = func.blocos[id_bloco];

    // * conta quantas definicoes foram empilhadas neste bloco para desempilhar ao sair
    std::vector<std::pair<uint32_t, uint32_t>> empilhados; // (reg_lua, tamanho_anterior)

    // * passo 1: processar instrucoes do bloco
    for (IR_Instr& instr : bloco.instrs) {
        if (instr.op == IR_Op::Phi) {
            // * phi define uma nova versao SSA para o registrador Lua em src[0].id
            uint32_t reg_lua = instr.src[0].id;
            if (reg_lua < pilhas.size()) {
                uint32_t novo_id = func.proximo_val_id++;
                empilhados.push_back({reg_lua, static_cast<uint32_t>(pilhas[reg_lua].size())});
                pilhas[reg_lua].push_back(novo_id);
                instr.dst.id = novo_id;
            }
            continue;
        }

        // * renomeia usos (src) antes de processar a definicao (dst)
        // * src[0] e src[1] sao registradores Lua para a maioria das instrucoes
        for (int s = 0; s < 3; ++s) {
            uint32_t reg_lua = instr.src[s].id;
            if (reg_lua < pilhas.size() && !pilhas[reg_lua].empty()) {
                instr.src[s].id = pilhas[reg_lua].back();
            }
        }

        // * renomeia definicao (dst): cria nova versao SSA
        // * dst.id antes da renomeacao contem o registrador Lua destino
        uint32_t reg_lua_dst = instr.dst.id;
        if (reg_lua_dst < pilhas.size()) {
            uint32_t novo_id = func.proximo_val_id++;
            empilhados.push_back({reg_lua_dst, static_cast<uint32_t>(pilhas[reg_lua_dst].size())});
            pilhas[reg_lua_dst].push_back(novo_id);
            instr.dst.id = novo_id;
        }
    }

    // * passo 2: preencher argumentos dos phis nos sucessores
    for (uint32_t s = 0; s < bloco.n_succ; ++s) {
        uint32_t id_suc = bloco.succ[s];
        if (id_suc >= func.blocos.size()) continue;

        IR_Bloco& suc = func.blocos[id_suc];

        // * determina qual posicao de predecessor este bloco ocupa no sucessor
        uint32_t pos_pred = 0;
        for (uint32_t p = 0; p < preds_[id_suc].size(); ++p) {
            if (preds_[id_suc][p] == id_bloco) {
                pos_pred = p;
                break;
            }
        }

        for (IR_Instr& phi : suc.instrs) {
            if (phi.op != IR_Op::Phi) break; // * phis estao sempre no inicio do bloco

            uint32_t reg_lua = phi.src[0].id;
            // * src[1] e src[2] guardam os argumentos do phi (um por predecessor)
            // * pos_pred 0 -> src[1], pos_pred 1 -> src[2]
            uint32_t idx_arg = 1 + pos_pred;
            if (idx_arg < 3 && reg_lua < pilhas.size() && !pilhas[reg_lua].empty()) {
                phi.src[idx_arg].id = pilhas[reg_lua].back();
            }
        }
    }

    // * passo 3: descer na arvore de dominadores
    for (uint32_t filho : filhos_dom_[id_bloco]) {
        renomear_bloco(func, filho, pilhas, contadores);
    }

    // * passo 4: desempilhar definicoes feitas neste bloco (restaura estado das pilhas)
    for (auto it = empilhados.rbegin(); it != empilhados.rend(); ++it) {
        uint32_t reg_lua        = it->first;
        uint32_t tamanho_antes  = it->second;
        if (reg_lua < pilhas.size()) {
            pilhas[reg_lua].resize(tamanho_antes);
        }
    }
}

void Construtor_SSA::renomear_variaveis(IR_Func& func) {
    if (func.blocos.empty()) return;

    // * determina o numero maximo de registradores Lua referenciados
    uint32_t max_reg = 0;
    for (const IR_Bloco& bloco : func.blocos) {
        for (const IR_Instr& instr : bloco.instrs) {
            if (instr.op == IR_Op::Phi) {
                max_reg = std::max(max_reg, instr.src[0].id + 1);
            } else {
                // * dst.id antes da renomeacao e o registrador Lua destino
                max_reg = std::max(max_reg, instr.dst.id + 1);
                for (int s = 0; s < 3; ++s) {
                    max_reg = std::max(max_reg, instr.src[s].id + 1);
                }
            }
        }
    }

    // * pilha de versoes SSA por registrador Lua, inicialmente vazias
    std::vector<std::vector<uint32_t>> pilhas(max_reg);
    std::vector<uint32_t> contadores(max_reg, 0);

    renomear_bloco(func, func.bloco_entrada, pilhas, contadores);
}

std::variant<IR_Func, DetalheErroSSA>
Construtor_SSA::construir(const PrototipoDecodificado& proto) {
    if (proto.instrucoes.empty()) {
        return DetalheErroSSA{ErroSSA::FuncaoVazia, "prototipo sem instrucoes"};
    }

    if (proto.tem_opcodes_nao_suportados) {
        return DetalheErroSSA{
            ErroSSA::BytecodeInvalido,
            "opcode nao suportado na posicao " +
                std::to_string(proto.primeiro_opcode_nao_suportado)
        };
    }

    if (proto.n_registradores < 0) {
        return DetalheErroSSA{ErroSSA::RegistradorForaDosLimites,
                              "n_registradores negativo"};
    }

    IR_Func func{};
    func.bloco_entrada   = 0;
    func.proximo_val_id  = 0;

    auto defs_reg = montar_blocos(func, proto);

    if (func.blocos.empty()) {
        return DetalheErroSSA{ErroSSA::FuncaoVazia, "nenhum bloco gerado"};
    }

    calcular_dominadores(func, defs_reg);

    renomear_variaveis(func);

    return func;
}
