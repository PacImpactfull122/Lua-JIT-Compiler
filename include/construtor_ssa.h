#pragma once

#include "ir_ssa.h"
#include "tipos.h"

#include <cstdint>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <variant>
#include <vector>

enum class ErroSSA : uint8_t {
    BytecodeInvalido,
    RegistradorForaDosLimites,
    FuncaoVazia,
};

struct DetalheErroSSA {
    ErroSSA     codigo;
    std::string descricao;
};

class Construtor_SSA {
public:
    // * retorna IR_Func ou erro se bytecode invalido
    std::variant<IR_Func, DetalheErroSSA> construir(const PrototipoDecodificado& proto);

private:
    // * monta blocos basicos e retorna mapa de registradores Lua definidos por bloco
    std::vector<std::unordered_set<uint32_t>>
    montar_blocos(IR_Func& func, const PrototipoDecodificado& proto);

    // * calcula dominadores imediatos usando algoritmo de Cooper iterativo
    void calcular_dominadores(IR_Func& func,
                               const std::vector<std::unordered_set<uint32_t>>& defs_reg);

    // * calcula fronteiras de dominancia a partir dos dominadores imediatos
    std::unordered_map<uint32_t, std::unordered_set<uint32_t>>
    calcular_fronteiras(const IR_Func& func,
                        const std::vector<uint32_t>& dom_imediato);

    // * insere instrucao phi no bloco para o registrador Lua reg
    void inserir_phi(IR_Bloco& bloco, uint32_t reg_lua, uint32_t& proximo_id);

    // * insere phis nos pontos de convergencia para todos os registradores
    void inserir_phis(IR_Func& func,
                      const std::unordered_map<uint32_t, std::unordered_set<uint32_t>>& fronteiras,
                      const std::vector<std::unordered_set<uint32_t>>& defs_reg,
                      uint32_t& proximo_id);

    // * renomeacao de variaveis SSA - implementada na tarefa 1.3
    void renomear_variaveis(IR_Func& func);

    // * predecessores de cada bloco, indexados por id do bloco
    std::vector<std::vector<uint32_t>> preds_;

    // * dominador imediato de cada bloco, preenchido em calcular_dominadores
    std::vector<uint32_t> dom_imediato_;

    // * filhos na arvore de dominadores, derivado de dom_imediato_
    std::vector<std::vector<uint32_t>> filhos_dom_;

    // * metodo auxiliar para o passo de renomeacao recursivo de Cytron
    void renomear_bloco(IR_Func& func,
                        uint32_t id_bloco,
                        std::vector<std::vector<uint32_t>>& pilhas,
                        std::vector<uint32_t>& contadores);
};
