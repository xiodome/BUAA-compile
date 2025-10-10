CC = gcc
CFLAGS = -g -Wall -I. -I..
SRC = compiler.c Lexer/lexer.c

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