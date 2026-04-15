#include "harness_benchmark.h"

#include <algorithm>
#include <cstdio>
#include <ctime>
#include <vector>

static int64_t agora_ns() {
    struct timespec ts{};
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return static_cast<int64_t>(ts.tv_sec) * 1000000000LL + ts.tv_nsec;
}

int64_t Harness_Benchmark::medir_mediana_us(std::function<void()> fn,
                                             int n, int warmup) {
    for (int i = 0; i < warmup; i++) {
        fn();
    }

    std::vector<int64_t> amostras(n);
    for (int i = 0; i < n; i++) {
        int64_t inicio = agora_ns();
        fn();
        int64_t fim = agora_ns();
        amostras[i] = (fim - inicio) / 1000;
    }

    std::sort(amostras.begin(), amostras.end());

    if (n % 2 == 1) {
        return amostras[n / 2];
    }
    return (amostras[n / 2 - 1] + amostras[n / 2]) / 2;
}

void Harness_Benchmark::adicionar_caso(CasoTeste caso) {
    casos_.push_back(std::move(caso));
}

void Harness_Benchmark::executar_todos() {
    resultados_.clear();
    for (auto& caso : casos_) {
        int64_t t_jit  = medir_mediana_us(caso.fn_jit,
                                           caso.n_execucoes, caso.n_warmup);
        int64_t t_int  = medir_mediana_us(caso.fn_interpretador,
                                           caso.n_execucoes, caso.n_warmup);
        double speedup = (t_jit > 0)
            ? static_cast<double>(t_int) / static_cast<double>(t_jit)
            : (t_int > 0 ? 999.0 : 1.0);

        resultados_.push_back({caso.nome, t_jit, t_int, speedup});
    }
}

void Harness_Benchmark::imprimir_tabela() const {
    printf("%-30s %15s %20s %10s\n",
           "nome", "tempo_jit_us", "tempo_interpretador_us", "speedup");
    printf("%-30s %15s %20s %10s\n",
           "------------------------------",
           "---------------",
           "--------------------",
           "----------");

    for (const auto& r : resultados_) {
        printf("%-30s %15lld %20lld %10.2f\n",
               r.nome.c_str(),
               static_cast<long long>(r.tempo_jit_us),
               static_cast<long long>(r.tempo_interpretador_us),
               r.speedup);

        if (r.tempo_jit_us > r.tempo_interpretador_us) {
            printf("aviso: regressao de desempenho em [%s]\n", r.nome.c_str());
        }
    }
}
