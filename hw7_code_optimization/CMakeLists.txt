cmake_minimum_required(VERSION 3.17)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(BUAACompiler LANGUAGES C)
    include(CTest)
endif()

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

file(GLOB ELEMENT_SRC CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/Element/*.c")
add_executable(Compiler
    compiler.c
    driver.c
    ${ELEMENT_SRC}
    Lexer/lexer.c
    Lexer/skip.c
    Parser/parser.c
    Parser/dealTool.c
    Parser/chooseType.c
    Symbol/symbol.c
    Symbol/processTool.c
    LLVM/llvm.c
    LLVM/llvmTools.c
    LLVM/toString.c
    LLVM/llvmGenerate.c
    Mid-end/Mid-end.c
    Mid-end/LLVMOptimizeTools.c
    Mid-end/LLVMOptimize_NONE.c
    Mid-end/LLVMOptimize_BASIC.c
    MIPS/mips.c
    MIPS/mipsTools.c
    MIPS/toString.c
    MIPS/mipsGenerate.c
    MIPS/physRegAlloca.c
    MIPS/liveness.c
    MIPS/interference.c
    MIPS/graphColor.c
    MIPS/graphGenerate.c
    Error/error.c
)
target_include_directories(Compiler PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(Compiler PRIVATE -Wall)
endif()
set_target_properties(Compiler PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)
set(REPO_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/..")

add_custom_target(run
    COMMAND $<TARGET_FILE:Compiler> "${REPO_ROOT}/examples/demo.sy" -O1
        -o "${CMAKE_BINARY_DIR}/demo/demo.s"
        --dump-dir "${CMAKE_BINARY_DIR}/demo/ir"
        --error-file "${CMAKE_BINARY_DIR}/demo/error.txt"
    DEPENDS Compiler
    VERBATIM
)

set(MARS_JAR "" CACHE FILEPATH "Optional local MARS 4.5 jar for execution tests")
set(MARS_JAVA "" CACHE FILEPATH "Optional Java executable for MARS execution tests")
if(BUILD_TESTING)
    add_executable(liveness_unit "${REPO_ROOT}/tests/liveness_unit.c" MIPS/liveness.c)
    target_include_directories(liveness_unit PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
    add_test(NAME compiler_liveness_unit COMMAND liveness_unit)
    add_executable(graph_color_unit "${REPO_ROOT}/tests/graph_color_unit.c"
        MIPS/liveness.c MIPS/interference.c MIPS/graphColor.c)
    target_include_directories(graph_color_unit PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
    if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(graph_color_unit PRIVATE -Wall)
    endif()
    add_test(NAME compiler_graph_color_unit COMMAND graph_color_unit)
    find_package(Python3 3.8 COMPONENTS Interpreter)
    if(Python3_Interpreter_FOUND)
        add_test(NAME compiler_regression
            COMMAND "${Python3_EXECUTABLE}" "${REPO_ROOT}/tests/run_tests.py"
                --compiler $<TARGET_FILE:Compiler> --compile-only
        )
        add_test(NAME compiler_liveness_integration
            COMMAND "${Python3_EXECUTABLE}" "${REPO_ROOT}/tests/run_liveness_tests.py"
                --compiler $<TARGET_FILE:Compiler>
        )
        add_test(NAME compiler_graph_color_integration
            COMMAND "${Python3_EXECUTABLE}" "${REPO_ROOT}/tests/run_graph_color_tests.py"
                --compiler $<TARGET_FILE:Compiler>
        )
        add_test(NAME compiler_regalloc_integration
            COMMAND "${Python3_EXECUTABLE}" "${REPO_ROOT}/tests/run_regalloc_tests.py"
                --compiler $<TARGET_FILE:Compiler>
        )
        add_test(NAME compiler_benchmark_static
            COMMAND "${Python3_EXECUTABLE}" "${REPO_ROOT}/benchmarks/run_benchmarks.py"
                --compiler $<TARGET_FILE:Compiler> --compile-only --repeats 1
                --output-root "${CMAKE_BINARY_DIR}/benchmarks/ctest"
        )
        add_test(NAME compiler_regalloc_benchmark_unit
            COMMAND "${Python3_EXECUTABLE}" "${REPO_ROOT}/tests/regalloc_benchmark_unit.py"
        )
        add_test(NAME compiler_regalloc_benchmark_static
            COMMAND "${Python3_EXECUTABLE}" "${REPO_ROOT}/benchmarks/run_regalloc_benchmarks.py"
                --compiler $<TARGET_FILE:Compiler> --compile-only --repeats 1
                --output-root "${CMAKE_BINARY_DIR}/regalloc-benchmarks/ctest"
        )
        add_custom_target(benchmark-static
            COMMAND "${Python3_EXECUTABLE}" "${REPO_ROOT}/benchmarks/run_benchmarks.py"
                --compiler $<TARGET_FILE:Compiler> --compile-only
                --output-root "${CMAKE_BINARY_DIR}/benchmarks"
            DEPENDS Compiler VERBATIM
        )
        add_custom_target(benchmark-regalloc-static
            COMMAND "${Python3_EXECUTABLE}" "${REPO_ROOT}/benchmarks/run_regalloc_benchmarks.py"
                --compiler $<TARGET_FILE:Compiler> --compile-only
                --output-root "${CMAKE_BINARY_DIR}/regalloc-benchmarks"
            DEPENDS Compiler VERBATIM
        )
        if(MARS_JAR)
            if(NOT EXISTS "${MARS_JAR}")
                message(FATAL_ERROR "MARS_JAR does not exist: ${MARS_JAR}")
            endif()
            set(MARS_JAVA_ARGS)
            if(MARS_JAVA)
                list(APPEND MARS_JAVA_ARGS --java "${MARS_JAVA}")
            endif()
            add_test(NAME compiler_mars
                COMMAND "${Python3_EXECUTABLE}" "${REPO_ROOT}/tests/run_tests.py"
                    --compiler $<TARGET_FILE:Compiler> --mars-jar "${MARS_JAR}"
                    ${MARS_JAVA_ARGS} --require-mars
            )
            add_test(NAME compiler_regalloc_mars
                COMMAND "${Python3_EXECUTABLE}" "${REPO_ROOT}/tests/run_regalloc_tests.py"
                    --compiler $<TARGET_FILE:Compiler> --mars-jar "${MARS_JAR}"
                    ${MARS_JAVA_ARGS}
            )
            add_custom_target(benchmark
                COMMAND "${Python3_EXECUTABLE}" "${REPO_ROOT}/benchmarks/run_benchmarks.py"
                    --compiler $<TARGET_FILE:Compiler> --mars-jar "${MARS_JAR}"
                    ${MARS_JAVA_ARGS} --output-root "${CMAKE_BINARY_DIR}/benchmarks"
                DEPENDS Compiler VERBATIM
            )
            add_custom_target(benchmark-regalloc
                COMMAND "${Python3_EXECUTABLE}" "${REPO_ROOT}/benchmarks/run_regalloc_benchmarks.py"
                    --compiler $<TARGET_FILE:Compiler> --mars-jar "${MARS_JAR}"
                    ${MARS_JAVA_ARGS} --output-root "${CMAKE_BINARY_DIR}/regalloc-benchmarks"
                DEPENDS Compiler VERBATIM
            )
        endif()
    else()
        message(WARNING "Python 3.8+ not found; regression tests are unavailable.")
    endif()
endif()
