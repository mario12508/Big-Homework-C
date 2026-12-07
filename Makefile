.PHONY: all build-and-run clean rebuild san

CFLAGS = -std=c11 -finput-charset=UTF-8 -fexec-charset=UTF-8
SRCS = main.c game.c hero.c item.c list.c monster.c rng.c save.c io.c combat.c
HEADERS = $(wildcard *.h)

WINDOWS = $(filter Windows_NT Windows32,$(OS) $(MAKE_HOST))
ifneq ($(WINDOWS),)
SHELL = cmd.exe
TARGET = game.exe
else
TARGET = game
endif

all: $(TARGET)

$(TARGET): $(SRCS) $(HEADERS) Makefile
	gcc $(CFLAGS) -o $@ $(SRCS)

build-and-run: $(TARGET)
ifneq ($(WINDOWS),)
	.\$(TARGET)
else
	./$(TARGET)
endif

clean:
ifneq ($(WINDOWS),)
	@if exist "$(TARGET)" del /Q "$(TARGET)"
else
	rm -f "$(TARGET)"
endif

rebuild:
	$(MAKE) clean
	$(MAKE) all

san:
	gcc -g -O0 -fsanitize=address,undefined,leak -fno-omit-frame-pointer $(SRCS) -o game
