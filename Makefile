# AI did write the makefiles, I suck at making makefiles. But I do write the C++ code ;)

CC ?= cc
CFLAGS ?= -Wall -Wextra -std=c11 -O2
CPPFLAGS += -Iinclude
EMXX ?= em++
EMXXFLAGS ?= -O2

TARGET := build/dumblang
SOURCES := $(wildcard src/*.c)
OBJECTS := $(patsubst src/%.c,build/%.o,$(SOURCES))
HEADERS := $(wildcard include/*.h)
WASM_DIR := build/wasm
WASM_SOURCE := src/wasm.cc
WASM_APP := $(WASM_DIR)/dumblang.js

.PHONY: all clean wasm wasm-hello

ifeq ($(strip $(SOURCES)),)
all:
	@echo "No C source files found in src/; nothing to build."
else
all: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CC) $(LDFLAGS) -o $@ $^ $(LDLIBS)

build/%.o: src/%.c $(HEADERS)
	mkdir -p $(@D)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@
endif

wasm: $(WASM_APP)

$(WASM_APP): $(WASM_SOURCE)
	mkdir -p $(@D)
	$(EMXX) $(CPPFLAGS) $(EMXXFLAGS) --no-entry $< -o $@

wasm-hello: $(WASM_HELLO)

$(WASM_HELLO_SOURCE):
	mkdir -p $(@D)
	printf '%s\n' '#include <iostream>' 'int main() { std::cout << "Hello, WebAssembly!" << std::endl; }' > $@

$(WASM_HELLO): $(WASM_HELLO_SOURCE)
	$(EMXX) $(EMXXFLAGS) $< -o $@

clean:
	rm -rf build
