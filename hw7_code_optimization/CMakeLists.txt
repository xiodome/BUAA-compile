cmake_minimum_required(VERSION 3.10)

project(Compiler C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED True)

add_compile_options(-g -Wall)

include_directories(. ..)

file(GLOB ELEMENT_SRC "Element/*.c")

set(SOURCES
    compiler.c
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
    MIPS/varAnalysis.c
    Error/error.c
)

add_executable(Compiler ${SOURCES})

add_custom_target(run
    COMMAND Compiler
    DEPENDS Compiler
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
)

add_custom_target(clean_all
    COMMAND ${CMAKE_COMMAND} -E rm -f ${CMAKE_CURRENT_BINARY_DIR}/Compiler.exe
    COMMAND ${CMAKE_COMMAND} -E rm -f ${CMAKE_CURRENT_BINARY_DIR}/*.o
)

#CC = gcc
#CFLAGS = -g -Wall -I. -I..
#SRC = compiler.c 																	\
#	  $(wildcard Element/*.c)														\
#	  Lexer/lexer.c Lexer/skip.c 													\
#	  Parser/parser.c Parser/dealTool.c Parser/chooseType.c							\
#	  Symbol/symbol.c Symbol/processTool.c                      					\
#	  LLVM/llvm.c LLVM/llvmTools.c LLVM/toString.c LLVM/llvmGenerate.c				\
#	  Mid-end/Mid-end.c Mid-end/LLVMOptimize.c										\
#	  MIPS/mips.c MIPS/mipsTools.c MIPS/toString.c MIPS/mipsGenerate.c				\
#	  MIPS/physRegAlloca.c															\
#	  Error/error.c																	\
#
#OBJ = $(SRC:.c=.o)
#TARGET = Compiler.exe
#
#$(TARGET): $(OBJ)
#	$(CC) $(CFLAGS) -o $@ $^
#
#%.o: %.c
#	$(CC) $(CFLAGS) -c $< -o $@
#
#run:
#	./$(TARGET)
#
#clean:
#	del /S /Q *.o $(TARGET)