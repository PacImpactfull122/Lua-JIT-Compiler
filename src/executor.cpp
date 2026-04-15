#include "executor.h"

#include <csignal>
#include <csetjmp>
#include <signal.h>

extern "C" {
#include "lua.h"
}

thread_local bool Executor::em_execucao_jit_ = false;
thread_local int  Executor::ultimo_sinal_     = 0;

// * contexto de recuperacao por thread para siglongjmp
static thread_local sigjmp_buf contexto_recuperacao;

void Executor::handler_sinal(int sig, siginfo_t* /*info*/, void* /*ctx*/) {
    if (Executor::em_execucao_jit_) {
        Executor::ultimo_sinal_ = sig;
        // ! siglongjmp restaura mascara de sinais, essencial para nao bloquear sinal apos captura
        siglongjmp(contexto_recuperacao, 1);
    }
}

ResultadoExecucao Executor::executar(const BlocoCompilado& bloco,
                                      lua_State* L,
                                      Gerenciador_Memoria& mem) {
    struct sigaction acao_nova{}, acao_sigsegv_antiga{}, acao_sigfpe_antiga{};
    acao_nova.sa_sigaction = handler_sinal;
    acao_nova.sa_flags     = SA_SIGINFO;
    sigemptyset(&acao_nova.sa_mask);

    sigaction(SIGSEGV, &acao_nova, &acao_sigsegv_antiga);
    sigaction(SIGFPE,  &acao_nova, &acao_sigfpe_antiga);

    em_execucao_jit_ = true;
    ultimo_sinal_    = 0;

    ResultadoExecucao resultado{0, false, 0};

    if (sigsetjmp(contexto_recuperacao, 1) == 0) {
        using FuncaoJIT = int (*)(lua_State*);
        auto fn = reinterpret_cast<FuncaoJIT>(bloco.endereco);
        int n = fn(L);
        resultado.n_retornos = n;
    } else {
        // * chegou aqui via siglongjmp apos excecao de hardware
        mem.liberar(static_cast<uint8_t*>(bloco.endereco), bloco.tamanho);
        resultado.erro       = true;
        resultado.codigo_erro = static_cast<int>(CodigoErro::ExcecaoHardware);
    }

    em_execucao_jit_ = false;

    sigaction(SIGSEGV, &acao_sigsegv_antiga, nullptr);
    sigaction(SIGFPE,  &acao_sigfpe_antiga,  nullptr);

    return resultado;
}
