CC = gcc
CFLAGS ?= -std=c11 -g -Wall
CPPFLAGS ?= -I.
PYTHON ?= python
BUILD = build-make
ifeq ($(OS),Windows_NT)
    EXE = .exe
endif
TARGET = $(BUILD)/Compiler$(EXE)
SRC = compiler.c driver.c $(wildcard Element/*.c Lexer/*.c Parser/*.c Symbol/*.c LLVM/*.c Mid-end/*.c MIPS/*.c Error/*.c)
OBJ = $(addprefix $(BUILD)/,$(SRC:.c=.o))
DEP = $(OBJ:.o=.d)

.PHONY: all run test clean
all: $(TARGET)

$(TARGET): $(OBJ)
	$(CC) $(LDFLAGS) -o "$@" $(OBJ) $(LDLIBS)

$(BUILD)/%.o: %.c
	cmake -E make_directory "$(@D)"
	$(CC) $(CPPFLAGS) $(CFLAGS) -MMD -MP -c "$<" -o "$@"

-include $(DEP)

run: $(TARGET)
	./$(TARGET) ../examples/demo.sy -O1 -o "$(BUILD)/demo/demo.s" --dump-dir "$(BUILD)/demo/ir" --error-file "$(BUILD)/demo/error.txt"

test: $(TARGET)
	$(PYTHON) ../tests/run_tests.py --compiler "$(TARGET)" --compile-only

clean:
	cmake -E rm -f $(OBJ) $(DEP) "$(TARGET)"
