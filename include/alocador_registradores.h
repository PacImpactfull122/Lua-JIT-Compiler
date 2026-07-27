#pragma once

#include <cstdint>
#include <vector>

struct AlocRegVida {
    uint32_t inicio;
    uint32_t fim;
    uint8_t  reg_orig;
    uint8_t  reg_fisico;
    bool     em_pilha;
};

struct AlocRegSlot {
    uint8_t  registrador;
    bool     ocupado;
    uint32_t fim_vida;
};

struct AlocRegEstado {
    std::vector<AlocRegVida> intervalos_vida;
    uint8_t n_reg_fisicos;
    int     n_spills;
};

void aloc_reg_calc_vida(const std::vector<uint8_t>& leituras,
                         const std::vector<uint8_t>& escritas,
                         AlocRegEstado& estado);

int aloc_reg_alocar(const std::vector<uint8_t>& leituras,
                     const std::vector<uint8_t>& escritas,
                     uint8_t n_reg_fisicos,
                     std::vector<uint8_t>& mapa_para_fisico,
                     std::vector<bool>& em_pilha);

int aloc_reg_estimar_spill(const std::vector<uint8_t>& leituras,
                            const std::vector<uint8_t>& escritas,
                            uint8_t n_reg_fisicos);
