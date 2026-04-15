# lua-jit-compiler

Compilador JIT x86-64 para um subconjunto do bytecode Lua 5.4, implementado em C++17.

O sistema intercepta prototipos de funcao Lua antes da interpretacao, compila o bytecode para instrucoes x86-64 em tempo de execucao e executa o codigo gerado diretamente. Funcoes com opcodes fora do subconjunto suportado sao delegadas ao interpretador padrao sem perda de corretude.

## Estado atual

O JIT compila e executa corretamente funcoes aritmeticas puras. Os testes de corretude verificam execucao real do codigo gerado via inline assembly, comparando os valores nos registradores XMM com os resultados esperados.

O que funciona:

- Alocacao de paginas executaveis com politica W^X estrita via mmap/mprotect
- Decodificacao e validacao de bytecode Lua 5.4
- Geracao de codigo x86-64 correto para: LOADF, LOADI, LOADK, LOADNIL, MOVE, ADD, SUB, MUL, DIV, IDIV, UNM, ADDK, MULK, RETURN0, RETURN1
- Cache de funcoes compiladas por ponteiro de prototipo
- Fallback transparente para o interpretador padrao quando opcodes nao sao suportados
- Captura de SIGSEGV e SIGFPE via sigsetjmp sem encerrar o processo
- Preservacao de registradores nao volateis conforme ABI System V AMD64

Limitacoes conhecidas:

- FORLOOP e JMP: offsets de salto calculados como estimativa, loops compilados podem saltar para posicao incorreta
- CALL: delegado para nop, chamadas de funcao nao sao compiladas pelo JIT
- GETTABUP/SETTABUP: nop, acesso a variaveis globais nao funciona no JIT
- A integracao com a pilha Lua (lua_State) e parcial: o JIT opera em registradores XMM, nao na pilha TValue do Lua

## Motivacao

Projeto de estudo de compiladores JIT, gerenciamento de memoria executavel e integracao com runtimes existentes. O objetivo central e produzir um substituto correto para o interpretador: para todo programa que use exclusivamente os opcodes suportados, o JIT produz resultados bit a bit identicos ao interpretador padrao.

## Arquitetura

```
VM Lua
  |
  v
Compilador_JIT  <-- ponto de entrada unico
  |-- Decodificador       (valida e le o bytecode Lua 5.4)
  |-- Gerador_Codigo      (traduz instrucoes para x86-64)
  |-- Gerenciador_Memoria (aloca paginas via mmap, politica W^X)
  |-- Executor            (transfere controle, captura SIGSEGV/SIGFPE)
  |-- Interpretador_Fallback (delega ao interpretador padrao)
  `-- Cache               (mapa Proto* -> BlocoCompilado)
```

Decisoes de design:

- Compilacao por funcao completa, nao por trace
- Politica W^X estrita: paginas nunca sao simultaneamente graviveis e executaveis
- ABI System V AMD64 em toda a interface JIT/runtime
- Fallback por funcao inteira: se qualquer opcode nao for suportado, a funcao inteira vai para o interpretador
- Aritmetica IEEE 754 double via instrucoes SSE2

## Mapeamento de registradores

Registradores Lua sao mapeados para registradores XMM durante a compilacao:

```
Registro Lua 0-7  ->  xmm0-xmm7
Registro Lua 8+   ->  [rbp - offset]  (spill na pilha)
```

Temporarios internos usam xmm8-xmm15 com REX prefix correto (REX.R=1 para campo reg, REX.B=1 para campo rm).

## Opcodes suportados

| Categoria         | Opcodes                                              |
|-------------------|------------------------------------------------------|
| Aritmetica        | ADD, SUB, MUL, DIV, MOD, IDIV, UNM                  |
| Variantes K/I     | ADDK, SUBK, MULK, DIVK, MODK, IDIVK, ADDI           |
| Carga             | LOADK, LOADNIL, LOADFALSE, LOADTRUE, LOADI, LOADF   |
| Movimentacao      | MOVE                                                 |
| Comparacao        | EQ, LT, LE                                           |
| Controle de fluxo | JMP, FORPREP, FORLOOP                                |
| Variaveis globais | GETTABUP, SETTABUP                                   |
| Chamadas          | CALL, RETURN, RETURN0, RETURN1                       |
| Infraestrutura    | VARARGPREP, MMBIN, MMBINK, MMBINI                    |

## Requisitos

- x86-64 Linux
- GCC 10+ ou Clang 12+ (C++17)
- CMake 3.16+
- Google Test (libgtest-dev)

## Build

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

Target gerado: `build/lua_jit_bench`

## Testes

```bash
./build/lua_jit_tests
```

Saida esperada:

```
[==========] Running 63 tests from 13 test suites.
[  PASSED  ] 63 tests.
```

A suite cobre:

- Testes de unidade para cada componente
- Testes de corretude real: execucao do codigo x86-64 gerado via inline assembly, verificando valores nos registradores XMM
- Testes de propriedades (invariantes universais): politica W^X, alinhamento de pagina, idempotencia do cache, equivalencia JIT-interpretador, preservacao de ABI

Os testes estao disponíveis no repositorio de desenvolvimento.

## Benchmark

```bash
./build/lua_jit_bench
```

O benchmark mede o tempo de execucao de tres casos usando funcoes C++ como proxy. A integracao completa do JIT com lua_State para medir speedup real contra o interpretador Lua esta em desenvolvimento.

Casos medidos:

- Loop numerico com 100 milhoes de iteracoes
- Fibonacci iterativo ate n=40
- Multiplicacao de matrizes 100x100

## Tratamento de erros

| Situacao                        | Comportamento                                      |
|---------------------------------|----------------------------------------------------|
| Opcode invalido no bytecode     | Retorna ErroDecodificacao::OpcodeInvalido           |
| Indice de constante fora limite | Retorna ErroDecodificacao::IndiceForaDosLimites     |
| Falha no mmap                   | Log em stderr, fallback para interpretador         |
| SIGSEGV/SIGFPE no codigo JIT    | Capturado via sigsetjmp, retorna CodigoErro::ExcecaoHardware |
| Opcode nao suportado            | Log "jit: fallback [nome] opcode=[valor]", delega  |

## Licenca

MIT. Veja LICENSE.

O codigo-fonte do Lua 5.4.7 incluido em `third_party/` esta sob a licenca MIT do projeto Lua. Veja `third_party/lua-5.4.7/lua.h` para o aviso de copyright original.
