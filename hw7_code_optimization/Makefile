CC = gcc
CFLAGS = -g -Wall -I. -I..
SRC = compiler.c 																	\
	  $(wildcard Element/*.c)														\
	  Lexer/lexer.c Lexer/skip.c 													\
	  Parser/parser.c Parser/dealTool.c Parser/chooseType.c							\
	  Symbol/symbol.c Symbol/processTool.c                      					\
	  LLVM/llvm.c LLVM/llvmTools.c LLVM/toString.c LLVM/llvmGenerate.c				\
	  Mid-end/Mid-end.c Mid-end/LLVMOptimizeTools.c									\
	  Mid-end/LLVMOptimize_NONE.c Mid-end/LLVMOptimize_BASIC.c						\
	  MIPS/mips.c MIPS/mipsTools.c MIPS/toString.c MIPS/mipsGenerate.c				\
	  MIPS/physRegAlloca.c MIPS/varAnalysis.c										\
	  Error/error.c																	\

OBJ = $(SRC:.c=.o)
TARGET = Compiler.exe

$(TARGET): $(OBJ)
	$(CC) $(CFLAGS) -o $@ $^

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

run:
	./$(TARGET)

clean:
	del /S /Q *.o $(TARGET)