# Contribuindo

## Requisitos

- GCC 10+ ou Clang 12+ com suporte a C++17
- CMake 3.16+
- Google Test (libgtest-dev)
- x86-64 Linux (obrigatorio, o gerador de codigo e especifico para essa arquitetura)

## Build e testes

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build
./build/lua_jit_tests
```

## Convencoes de codigo

- Todos os identificadores em portugues (variaveis, funcoes, classes, tipos)
- Comentarios apenas com prefixo `// !` para alertas criticos ou `// *` para contexto nao obvio
- Sem emojis em nenhum artefato do projeto
- Sem codigo morto ou comentado

## Estrutura

```
src/          implementacao dos componentes
include/      headers publicos
tests/
  unidade/    testes de unidade com Google Test
  propriedades/ testes de propriedades (invariantes universais)
third_party/  codigo-fonte do Lua 5.4.7 (bundled)
```

## Adicionando suporte a novos opcodes

1. Adicionar o opcode em `OPCODES_SUPORTADOS` em `src/decodificador.cpp`
2. Implementar `emitir_<opcode>` em `src/gerador_codigo.cpp`
3. Adicionar o case no switch de `gerar()` em `src/gerador_codigo.cpp`
4. Escrever testes de unidade e de propriedade correspondentes

## Pull requests

- Cada PR deve manter todos os 50 testes passando
- Novos opcodes devem ter cobertura de teste de corretude semantica
- Sem regressao de performance nos casos de benchmark obrigatorios
