CC = gcc
CFLAGS = -Wall -Iinclude

ifeq ($(OS),Windows_NT)
    EXE = bin/roguelike.exe
    LIBS = -Llib -lraylib -lopengl32 -lgdi32 -lwinmm
else
    EXE = bin/roguelike
    LIBS = -lraylib -lGL -lm -lpthread -ldl -lrt -lX11
endif

run: all
	./$(EXE)

all:
	mkdir -p bin
	$(CC) *.c -o $(EXE) $(CFLAGS) $(LIBS)

clean:
	rm -f $(EXE)