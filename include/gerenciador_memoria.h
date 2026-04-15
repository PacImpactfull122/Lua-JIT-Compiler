#pragma once

#include <cstdint>
#include <cstddef>
#include <vector>

class Gerenciador_Memoria {
public:
    Gerenciador_Memoria() = default;
    ~Gerenciador_Memoria();

    uint8_t* alocar_rw(size_t tamanho);
    bool     tornar_executavel(uint8_t* pagina, size_t tamanho);
    void     liberar(uint8_t* pagina, size_t tamanho);

    int  ultimo_errno() const { return ultimo_errno_; }
    size_t total_blocos_ativos() const { return blocos_ativos_.size(); }

private:
    struct EntradaBloco {
        uint8_t* endereco;
        size_t   tamanho;
    };

    std::vector<EntradaBloco> blocos_ativos_;
    int ultimo_errno_ = 0;
};
