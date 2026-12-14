# Сборка игры «Объезд»
# Linux:   make
# Windows: mingw32-make
# Окно, графика и клавиатура - библиотека SDL3

CC = gcc
CFLAGS = -std=c99 -Wall -Wextra -O2

SRC = src/main.c src/core.c src/vm.c src/forth.c
HDR = src/vm.h src/forth.h src/core.h

ifeq ($(OS),Windows_NT)
    SHELL = cmd.exe
    EXE = .exe
    RM = del /Q
    RUN =
    # папка SDL3 для MinGW, можно задать: mingw32-make SDL=путь
    SDL = D:/Tools/SDL3/SDL3-3.4.22/x86_64-w64-mingw32
    SDL_FLAGS = -I$(SDL)/include -L$(SDL)/lib -lmingw32 -lSDL3
    DLL = SDL3.dll
else
    EXE =
    RM = rm -f
    RUN = ./
    SDL_FLAGS = $(shell pkg-config --cflags --libs sdl3)
    DLL =
endif

all: game$(EXE) $(DLL)

game$(EXE): $(SRC) $(HDR)
	$(CC) $(CFLAGS) -o $@ $(SRC) $(SDL_FLAGS)

# 32-битная сборка для Linux (процессор i386): нужны gcc-multilib
# и SDL3, собранная под i386 (по умолчанию установлена в /usr/local/i386)
SDL32 = /usr/local/i386

game32: $(SRC) $(HDR)
	$(CC) $(CFLAGS) -m32 -o $@ $(SRC) -I$(SDL32)/include -L$(SDL32)/lib -Wl,-rpath,$(SDL32)/lib -lSDL3

# на Windows рядом с игрой нужна библиотека SDL3.dll
SDL3.dll:
	copy "$(subst /,\,$(SDL))\bin\SDL3.dll" .

# Модульные тесты
test_vm$(EXE): tests/test_vm.c tests/check.h src/vm.c src/vm.h
	$(CC) $(CFLAGS) -o $@ tests/test_vm.c src/vm.c

test_forth$(EXE): tests/test_forth.c tests/check.h src/vm.c src/forth.c $(HDR)
	$(CC) $(CFLAGS) -o $@ tests/test_forth.c src/vm.c src/forth.c

test: test_vm$(EXE) test_forth$(EXE)
	$(RUN)test_vm$(EXE)
	$(RUN)test_forth$(EXE)

# Фаззинг. В Linux лучше запускать с проверкой памяти:
# make fuzz FUZZFLAGS="-g -fsanitize=address,undefined -fno-sanitize-recover=all"
FUZZFLAGS =

run_fuzz$(EXE): tests/fuzz.c src/vm.c src/forth.c $(HDR)
	$(CC) $(CFLAGS) $(FUZZFLAGS) -o $@ tests/fuzz.c src/vm.c src/forth.c

fuzz: run_fuzz$(EXE)
	$(RUN)run_fuzz$(EXE)

# Веб-версия: тот же main.c, Emscripten подключает SDL3 (-sUSE_SDL=3),
# и SDL рисует на <canvas> в браузере. Получается один файл game.html,
# скрипт игры встроен внутрь. Путь к компилятору: make web EMCC=путь/к/emcc
EMCC = emcc

web: game.html

game.html: $(SRC) $(HDR) scripts/game.fs
	$(EMCC) -O2 -o game.html $(SRC) -sUSE_SDL=3 --embed-file scripts/game.fs -sSINGLE_FILE=1

clean:
	-$(RM) game$(EXE) game32 test_vm$(EXE) test_forth$(EXE) run_fuzz$(EXE) game.html $(DLL)

.PHONY: all test fuzz web clean
