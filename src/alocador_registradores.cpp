#include "alocador_registradores.h"
#include <algorithm>
#include <cstring>
#include <climits>

void aloc_reg_calc_vida(const std::vector<uint8_t>& leituras,
                         const std::vector<uint8_t>& escritas,
                         AlocRegEstado& estado) {
    estado.intervalos_vida.clear();
    uint8_t max_reg = 0;
    for (auto r : leituras) if (r > max_reg) max_reg = r;
    for (auto r : escritas) if (r > max_reg) max_reg = r;

    std::vector<uint32_t> primeiro_escrita(max_reg + 1, UINT32_MAX);
    std::vector<uint32_t> ultimo_uso(max_reg + 1, 0);
    std::vector<bool> usado(max_reg + 1, false);

    for (size_t i = 0; i < escritas.size(); i++) {
        uint8_t r = escritas[i];
        if (primeiro_escrita[r] > i) primeiro_escrita[r] = (uint32_t)i;
        ultimo_uso[r] = (uint32_t)i;
        usado[r] = true;
    }
    for (size_t i = 0; i < leituras.size(); i++) {
        uint8_t r = leituras[i];
        if (primeiro_escrita[r] > i) primeiro_escrita[r] = (uint32_t)i;
        ultimo_uso[r] = (uint32_t)i;
        usado[r] = true;
    }

    for (uint8_t i = 0; i <= max_reg; i++) {
        if (!usado[i]) continue;
        AlocRegVida v;
        v.inicio = primeiro_escrita[i];
        v.fim = ultimo_uso[i];
        v.reg_orig = i;
        v.reg_fisico = i;
        v.em_pilha = false;
        estado.intervalos_vida.push_back(v);
    }

    std::sort(estado.intervalos_vida.begin(), estado.intervalos_vida.end(),
              [](const AlocRegVida& a, const AlocRegVida& b) {
                  return a.inicio < b.inicio;
              });
}

int aloc_reg_alocar(const std::vector<uint8_t>& leituras,
                     const std::vector<uint8_t>& escritas,
                     uint8_t n_reg_fisicos,
                     std::vector<uint8_t>& mapa_para_fisico,
                     std::vector<bool>& em_pilha) {
    AlocRegEstado estado;
    aloc_reg_calc_vida(leituras, escritas, estado);

    uint8_t max_idx = 0;
    for (auto& iv : estado.intervalos_vida)
        if (iv.reg_orig > max_idx) max_idx = iv.reg_orig;

    mapa_para_fisico.assign(max_idx + 1, 0);
    em_pilha.assign(max_idx + 1, true);

    if (n_reg_fisicos == 0) return (int)estado.intervalos_vida.size();

    std::vector<AlocRegSlot> slots(n_reg_fisicos);
    for (uint8_t i = 0; i < n_reg_fisicos; i++) {
        slots[i].registrador = i;
        slots[i].ocupado = false;
        slots[i].fim_vida = 0;
    }

    int n_spills = 0;

    for (auto& iv : estado.intervalos_vida) {
        int livre = -1;
        int mais_distante = -1;
        uint32_t maior_fim = 0;

        for (int s = 0; s < (int)n_reg_fisicos; s++) {
            if (!slots[s].ocupado) {
                livre = s;
                break;
            }
            if (slots[s].fim_vida > maior_fim) {
                maior_fim = slots[s].fim_vida;
                mais_distante = s;
            }
        }

        if (livre >= 0) {
            slots[livre].ocupado = true;
            slots[livre].fim_vida = iv.fim;
            mapa_para_fisico[iv.reg_orig] = (uint8_t)livre;
            em_pilha[iv.reg_orig] = false;
        } else if (mais_distante >= 0) {
            if (maior_fim > iv.fim) {
                slots[mais_distante].fim_vida = iv.fim;
                mapa_para_fisico[iv.reg_orig] = slots[mais_distante].registrador;
                em_pilha[iv.reg_orig] = false;
            } else {
                em_pilha[iv.reg_orig] = true;
                n_spills++;
            }
        } else {
            em_pilha[iv.reg_orig] = true;
            n_spills++;
        }
    }

    return n_spills;
}

int aloc_reg_estimar_spill(const std::vector<uint8_t>& leituras,
                            const std::vector<uint8_t>& escritas,
                            uint8_t n_reg_fisicos) {
    std::vector<uint8_t> mapa;
    std::vector<bool> pilha;
    return aloc_reg_alocar(leituras, escritas, n_reg_fisicos, mapa, pilha);
}
