#include "gerenciador_memoria.h"

#include <cerrno>
#include <algorithm>
#include <sys/mman.h>

static size_t arredondar_pagina(size_t tamanho) {
    // * tamanho de pagina fixo em x86-64 linux
    constexpr size_t TAMANHO_PAGINA = 4096;
    return (tamanho + TAMANHO_PAGINA - 1) & ~(TAMANHO_PAGINA - 1);
}

uint8_t* Gerenciador_Memoria::alocar_rw(size_t tamanho) {
    size_t tamanho_alinhado = arredondar_pagina(tamanho);
    void* ptr = mmap(nullptr, tamanho_alinhado,
                     PROT_READ | PROT_WRITE,
                     MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (ptr == MAP_FAILED) {
        ultimo_errno_ = errno;
        return nullptr;
    }
    blocos_ativos_.push_back({static_cast<uint8_t*>(ptr), tamanho_alinhado});
    return static_cast<uint8_t*>(ptr);
}

bool Gerenciador_Memoria::tornar_executavel(uint8_t* pagina, size_t tamanho) {
    size_t tamanho_alinhado = arredondar_pagina(tamanho);
    // ! nunca deixar wx simultaneo, mprotect troca atomicamente
    int resultado = mprotect(pagina, tamanho_alinhado, PROT_READ | PROT_EXEC);
    if (resultado != 0) {
        ultimo_errno_ = errno;
        return false;
    }
    return true;
}

void Gerenciador_Memoria::liberar(uint8_t* pagina, size_t tamanho) {
    auto it = std::find_if(blocos_ativos_.begin(), blocos_ativos_.end(),
        [pagina](const EntradaBloco& b) { return b.endereco == pagina; });
    if (it != blocos_ativos_.end()) {
        munmap(pagina, it->tamanho);
        blocos_ativos_.erase(it);
    } else {
        munmap(pagina, tamanho);
    }
}

Gerenciador_Memoria::~Gerenciador_Memoria() {
    for (auto& bloco : blocos_ativos_) {
        munmap(bloco.endereco, bloco.tamanho);
    }
    blocos_ativos_.clear();
}
