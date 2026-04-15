# Contribuindo

## Requisitos

- GCC 10+ ou Clang 12+ com suporte a C++17
- CMake 3.16+
- x86-64 Linux (obrigatorio, o gerador de codigo e especifico para essa arquitetura)

## Build

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/lua_jit_bench
```

## Convencoes de codigo

- Todos os identificadores em portugues (variaveis, funcoes, classes, tipos)
- Comentarios apenas com prefixo `// !` para alertas criticos ou `// *` para contexto nao obvio
- Sem codigo morto ou comentado

## Estrutura

```
src/          implementacao dos componentes
include/      headers publicos
third_party/  codigo-fonte do Lua 5.4.7 (bundled)
```

## Adicionando suporte a novos opcodes

1. Adicionar o opcode em `OPCODES_SUPORTADOS` em `src/decodificador.cpp`
2. Implementar `emitir_<opcode>` em `src/gerador_codigo.cpp`
3. Adicionar o case no switch de `gerar()` em `src/gerador_codigo.cpp`

## Pull requests

- Novos opcodes devem ter implementacao verificada contra o interpretador padrao
- Sem regressao nos casos de benchmark
