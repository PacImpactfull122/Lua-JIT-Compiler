#pragma once

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

struct CasoTeste {
    std::string              nome;
    std::function<void()>    fn_jit;
    std::function<void()>    fn_interpretador;
    int                      n_execucoes;
    int                      n_warmup;
};

struct ResultadoBenchmark {
    std::string nome;
    int64_t     tempo_jit_us;
    int64_t     tempo_interpretador_us;
    double      speedup;
};

class Harness_Benchmark {
public:
    void adicionar_caso(CasoTeste caso);
    void executar_todos();
    void imprimir_tabela() const;

    const std::vector<ResultadoBenchmark>& resultados() const { return resultados_; }

    int64_t medir_mediana_us(std::function<void()> fn, int n, int warmup);

private:
    std::vector<CasoTeste>          casos_;
    std::vector<ResultadoBenchmark> resultados_;
};
