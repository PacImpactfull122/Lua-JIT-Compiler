#include "compilador_jit.h"

#include <cstdio>
#include <cstring>

extern "C" {
#include "lobject.h"
#include "lstring.h"
}

static constexpr size_t CAPACIDADE_BUFFER = 65536;

Compilador_JIT::Compilador_JIT(lua_State* L) : L_(L) {}

Compilador_JIT::~Compilador_JIT() {
    for (auto& par : cache_) {
        gerenciador_memoria_.liberar(
            static_cast<uint8_t*>(par.second.endereco),
            par.second.tamanho);
    }
    cache_.clear();
}

BlocoCompilado* Compilador_JIT::obter_ou_compilar(const Proto* proto) {
    auto it = cache_.find(proto);
    if (it != cache_.end()) {
        return &it->second;
    }

    auto resultado_dec = decodificador_.decodificar(proto);
    if (resultado_dec.erro != ErroDecodificacao::Nenhum) {
        fprintf(stderr, "jit: erro de decodificacao [%d]\n",
                static_cast<int>(resultado_dec.erro));
        return nullptr;
    }

    const PrototipoDecodificado& pd = *resultado_dec.prototipo;

    if (pd.tem_opcodes_nao_suportados) {
        const char* nome = "";
        if (proto->source) {
            nome = getstr(proto->source);
        }
        fprintf(stderr, "jit: fallback [%s] opcode=[%d]\n",
                nome, pd.primeiro_opcode_nao_suportado);
        // ! nao insere no cache quando ha fallback
        return nullptr;
    }

    uint8_t* pagina = gerenciador_memoria_.alocar_rw(CAPACIDADE_BUFFER);
    if (!pagina) {
        fprintf(stderr, "jit: falha ao alocar memoria, errno=%d\n",
                gerenciador_memoria_.ultimo_errno());
        return nullptr;
    }

    size_t bytes = gerador_.gerar(pd, pagina, CAPACIDADE_BUFFER);
    if (bytes == 0) {
        fprintf(stderr, "jit: falha na geracao de codigo\n");
        gerenciador_memoria_.liberar(pagina, CAPACIDADE_BUFFER);
        return nullptr;
    }

    if (!gerenciador_memoria_.tornar_executavel(pagina, CAPACIDADE_BUFFER)) {
        fprintf(stderr, "jit: falha ao tornar pagina executavel, errno=%d\n",
                gerenciador_memoria_.ultimo_errno());
        gerenciador_memoria_.liberar(pagina, CAPACIDADE_BUFFER);
        return nullptr;
    }

    BlocoCompilado bloco{pagina, CAPACIDADE_BUFFER};
    cache_[proto] = bloco;
    return &cache_[proto];
}

ResultadoExecucao Compilador_JIT::executar_funcao(const Proto* proto, lua_State* L) {
    auto resultado_dec = decodificador_.decodificar(proto);

    if (resultado_dec.erro != ErroDecodificacao::Nenhum) {
        return {0, true, static_cast<int>(CodigoErro::BytecodeInvalido)};
    }

    const PrototipoDecodificado& pd = *resultado_dec.prototipo;

    if (pd.tem_opcodes_nao_suportados) {
        const char* nome = "";
        if (proto->source) {
            nome = getstr(proto->source);
        }
        fprintf(stderr, "jit: fallback [%s] opcode=[%d]\n",
                nome, pd.primeiro_opcode_nao_suportado);
        return fallback_.executar(proto, L);
    }

    BlocoCompilado* bloco = obter_ou_compilar(proto);
    if (!bloco) {
        return fallback_.executar(proto, L);
    }

    return executor_.executar(*bloco, L, gerenciador_memoria_);
}
