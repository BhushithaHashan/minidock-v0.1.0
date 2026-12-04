CC ?= gcc
AR ?= ar
CFLAGS ?= -Wall -Wextra -g
CFLAGS += -Iinclude -D_GNU_SOURCE

BIN := fin_out
HEADERS := $(wildcard include/*.h)
OBJ = $(patsubst src/%.c,build/%.o,$(wildcard src/*.c))

all : $(BIN)

$(BIN):$(OBJ)
	$(CC) $(CFLAGS) $(OBJ) -o $@ 
build/%.o:src/%.c $(HEADERS) | build
	$(CC) $(CFLAGS) -c $< -o $@


build:
	mkdir -p build
clear:
	rm -rf build $(BIN)

.PHONY:all clean 
