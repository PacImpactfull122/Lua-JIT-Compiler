cmake_minimum_required(VERSION 3.16)
project(lua_jit_compiler CXX C)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_C_STANDARD 11)

set(LUA_SRC_DIR ${CMAKE_SOURCE_DIR}/third_party/lua-5.4.7)

set(LUA_CORE_SOURCES
    ${LUA_SRC_DIR}/lapi.c ${LUA_SRC_DIR}/lauxlib.c ${LUA_SRC_DIR}/lbaselib.c
    ${LUA_SRC_DIR}/lcode.c ${LUA_SRC_DIR}/lcorolib.c ${LUA_SRC_DIR}/lctype.c
    ${LUA_SRC_DIR}/ldblib.c ${LUA_SRC_DIR}/ldebug.c ${LUA_SRC_DIR}/ldo.c
    ${LUA_SRC_DIR}/ldump.c ${LUA_SRC_DIR}/lfunc.c ${LUA_SRC_DIR}/lgc.c
    ${LUA_SRC_DIR}/linit.c ${LUA_SRC_DIR}/liolib.c ${LUA_SRC_DIR}/llex.c
    ${LUA_SRC_DIR}/lmathlib.c ${LUA_SRC_DIR}/lmem.c ${LUA_SRC_DIR}/loadlib.c
    ${LUA_SRC_DIR}/lobject.c ${LUA_SRC_DIR}/lopcodes.c ${LUA_SRC_DIR}/loslib.c
    ${LUA_SRC_DIR}/lparser.c ${LUA_SRC_DIR}/lstate.c ${LUA_SRC_DIR}/lstring.c
    ${LUA_SRC_DIR}/lstrlib.c ${LUA_SRC_DIR}/ltable.c ${LUA_SRC_DIR}/ltablib.c
    ${LUA_SRC_DIR}/ltm.c ${LUA_SRC_DIR}/lundump.c ${LUA_SRC_DIR}/lutf8lib.c
    ${LUA_SRC_DIR}/lvm.c ${LUA_SRC_DIR}/lzio.c
)

add_library(lua_embutida STATIC ${LUA_CORE_SOURCES})
target_include_directories(lua_embutida PUBLIC ${LUA_SRC_DIR})
target_compile_options(lua_embutida PRIVATE -w)

set(JIT_SOURCES
    src/gerenciador_memoria.cpp
    src/decodificador.cpp
    src/gerador_codigo.cpp
    src/executor.cpp
    src/compilador_jit.cpp
    src/interpretador_fallback.cpp
    src/harness_benchmark.cpp
    src/alocador_registradores.cpp
)

add_library(lua_jit_lib STATIC ${JIT_SOURCES})
target_include_directories(lua_jit_lib PUBLIC include ${LUA_SRC_DIR})
target_link_libraries(lua_jit_lib PUBLIC lua_embutida)
target_compile_options(lua_jit_lib PRIVATE -Wall -Wextra -O2)

add_executable(lua_jit_bench src/bench_main.cpp)
target_link_libraries(lua_jit_bench PRIVATE lua_jit_lib)
target_compile_options(lua_jit_bench PRIVATE -O2)
