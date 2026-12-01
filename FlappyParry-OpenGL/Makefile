# Alternativa ao CMake. Requer pkg-config + libsdl2-dev + libgl1-mesa-dev.
CC      ?= gcc
CFLAGS  ?= -O2 -std=c99 -Wall -Wextra
SDL_CFLAGS := $(shell pkg-config --cflags sdl2 2>/dev/null)
SDL_LIBS   := $(shell pkg-config --libs sdl2 2>/dev/null)
LIBS    := $(SDL_LIBS) -lGL -lm

SRC := $(wildcard src/*.c)
BIN := flappy_parry_gl

all: $(BIN)

$(BIN): $(SRC) $(wildcard src/*.h) $(wildcard stb/*.h)
	$(CC) $(CFLAGS) -Isrc -Istb $(SDL_CFLAGS) -o $@ $(SRC) $(LIBS)

run: $(BIN)
	./$(BIN)

clean:
	rm -f $(BIN) flappy_parry.ppm

.PHONY: all run clean
