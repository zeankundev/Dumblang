# AI did write the makefiles, I suck at making makefiles. But I do write the C++ code ;)

CXX ?= c++
CXXFLAGS ?= -Wall -Wextra -std=c++20 -O2
CPPFLAGS += -Iinclude
EMXX ?= em++
EMXXFLAGS ?= -O2

TARGET := build/dumblang
WASM_DIR := build/wasm
WASM_SOURCE := src/wasm.cc
WEB_FILES := index.html app.js index.css
WASM_APP := $(WASM_DIR)/dumblang.js
WASM_HELLO_SOURCE := $(WASM_DIR)/hello.cpp
WASM_HELLO := $(WASM_DIR)/hello.js
SOURCES := $(filter-out $(WASM_SOURCE),$(wildcard src/*.cc))
OBJECTS := $(patsubst src/%.cc,build/%.o,$(SOURCES))

.PHONY: all clean wasm wasm-hello

all: $(TARGET)

# Relink when sources are removed as well as when objects change.
$(TARGET): $(OBJECTS) src Makefile
	$(CXX) $(CXXFLAGS) $(LDFLAGS) -o $@ $(OBJECTS) $(LDLIBS)

build/%.o: src/%.cc Makefile
	mkdir -p $(@D)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -MMD -MP -c $< -o $@

-include $(OBJECTS:.o=.d)

wasm: $(WASM_APP) $(WASM_APP:.js=.wasm) $(addprefix $(WASM_DIR)/,$(WEB_FILES))

$(WASM_DIR)/%: web/%
	mkdir -p $(@D)
	cp $< $@

$(WASM_APP) $(WASM_APP:.js=.wasm) &: $(WASM_SOURCE) src/interpreter.cc include/interpreter.hh Makefile
	mkdir -p $(@D)
	$(EMXX) $(CPPFLAGS) $(EMXXFLAGS) -std=c++20 -fexceptions --no-entry \
		-sMODULARIZE=1 -sEXPORT_NAME=createDumblang -sEXPORTED_RUNTIME_METHODS=ccall \
		$(filter %.cc,$^) -o $(WASM_APP)

wasm-hello: $(WASM_HELLO) $(WASM_HELLO:.js=.wasm)

$(WASM_HELLO_SOURCE):
	mkdir -p $(@D)
	printf '%s\n' '#include <iostream>' 'int main() { std::cout << "Hello, WebAssembly!" << std::endl; }' > $@

$(WASM_HELLO) $(WASM_HELLO:.js=.wasm) &: $(WASM_HELLO_SOURCE) Makefile
	$(EMXX) $(EMXXFLAGS) $< -o $(WASM_HELLO)

clean:
	rm -rf build
