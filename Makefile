# MikuPadConfig (diva_padcfg.dll) for DivaModLoader: MinGW-w64, static runtime (no extra DLLs).
#   make -j 16          build/diva_padcfg.dll
#   make test           host tests (model, config, the 1.0.6 screen logic)
# tools/refcap/install-padcfg.sh builds it and installs the mod. docs/code/padcfg.md
NICE ?= nice -n 19
CXX_WIN ?= x86_64-w64-mingw32-g++
CXX_HOST ?= g++
CXXFLAGS ?= -O2 -std=c++20 -Wall -Wextra -Werror
WIN_FLAGS = -static -static-libgcc -static-libstdc++ -shared -s -Wl,--kill-at

SRC = src/main.cpp src/config.cpp src/model.cpp src/play.cpp src/hook.cpp src/keycfg.cpp src/screen.cpp src/ps4.cpp src/ps4art.cpp
HDR = $(wildcard src/*.h)
B = build

all: $(B)/diva_padcfg.dll

$(B)/win/%.o: src/%.cpp $(HDR) | $(B)/win
	$(NICE) $(CXX_WIN) $(CXXFLAGS) -c $< -o $@

$(B)/diva_padcfg.dll: $(SRC:src/%.cpp=$(B)/win/%.o)
	$(NICE) $(CXX_WIN) $(CXXFLAGS) $(WIN_FLAGS) $^ -o $@

$(B)/tests: tests/tests.cpp src/model.cpp src/screen.cpp src/ps4art.cpp $(HDR) | $(B)
	$(NICE) $(CXX_HOST) $(CXXFLAGS) -g tests/tests.cpp src/model.cpp src/screen.cpp src/ps4art.cpp -o $@

test: $(B)/tests
	./$(B)/tests ../../mods/MikuPadConfig/config.toml

$(B) $(B)/win:
	mkdir -p $@

.PHONY: all test
