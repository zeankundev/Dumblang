CC ?= cc
CFLAGS ?= -Wall -Wextra -std=c11 -O2
CPPFLAGS += -Iinclude

TARGET := build/app
SOURCES := $(wildcard src/*.c)
OBJECTS := $(patsubst src/%.c,build/%.o,$(SOURCES))
HEADERS := $(wildcard include/*.h)

.PHONY: all clean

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

clean:
	rm -rf build
