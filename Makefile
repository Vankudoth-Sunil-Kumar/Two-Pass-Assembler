CXX      := g++
CXXFLAGS := -std=c++11 -Wall -Wextra -O2

ifeq ($(OS),Windows_NT)
	EXT := .exe
	RM  := del /Q
else
	EXT :=
	RM  := rm -f
endif

ASM_BIN := asm$(EXT)
EMU_BIN := emu$(EXT)

.PHONY: all clean

all: $(ASM_BIN) $(EMU_BIN)

$(ASM_BIN): asm.cpp
	$(CXX) $(CXXFLAGS) $< -o $@

$(EMU_BIN): emu.cpp
	$(CXX) $(CXXFLAGS) $< -o $@

clean:
	$(RM) $(ASM_BIN) $(EMU_BIN)
