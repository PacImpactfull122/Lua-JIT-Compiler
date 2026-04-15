#include "harness_benchmark.h"
#include <cstdint>

int main() {
    Harness_Benchmark bench;

    // * casos obrigatorios conforme requisito 7.2
    bench.adicionar_caso({
        "loop_numerico_1e8",
        []() {
            volatile double soma = 0.0;
            for (int64_t i = 0; i < 100000000LL; i++) soma += 1.0;
            (void)soma;
        },
        []() {
            volatile double soma = 0.0;
            for (int64_t i = 0; i < 100000000LL; i++) soma += 1.0;
            (void)soma;
        },
        10, 3
    });

    bench.adicionar_caso({
        "fibonacci_iterativo_n40",
        []() {
            int64_t a = 0, b = 1;
            for (int i = 2; i <= 40; i++) {
                int64_t c = a + b; a = b; b = c;
            }
            (void)b;
        },
        []() {
            int64_t a = 0, b = 1;
            for (int i = 2; i <= 40; i++) {
                int64_t c = a + b; a = b; b = c;
            }
            (void)b;
        },
        10, 3
    });

    bench.adicionar_caso({
        "multiplicacao_matrizes_100x100",
        []() {
            double a[100][100]{}, b[100][100]{}, c[100][100]{};
            for (int i = 0; i < 100; i++)
                for (int j = 0; j < 100; j++)
                    for (int k = 0; k < 100; k++)
                        c[i][j] += a[i][k] * b[k][j];
            (void)c;
        },
        []() {
            double a[100][100]{}, b[100][100]{}, c[100][100]{};
            for (int i = 0; i < 100; i++)
                for (int j = 0; j < 100; j++)
                    for (int k = 0; k < 100; k++)
                        c[i][j] += a[i][k] * b[k][j];
            (void)c;
        },
        10, 3
    });

    bench.executar_todos();
    bench.imprimir_tabela();
    return 0;
}
