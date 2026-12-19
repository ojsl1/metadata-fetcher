#build conf
JOBS := $(shell nproc)

#compiler
CXX := g++

#compiler flags
CPPFLAGS := -Iinclude $(shell pkg-config --cflags sdl2 glew)
						#SDL2_mixer SDL2_image SDL2_ttf
CXXFLAGS := -std=c++17 -g -Wall

#linker flags
LDFLAGS :=
LDLIBS := $(shell pkg-config --libs sdl2 glew) \
			-lSDL2_image -lSDL2_mixer -lSDL2_ttf -lpng

#project structure
SRC_DIR := src
BUILD_DIR := build
HEADERS := $(wildcard include/*.h)

#object files
OBJS = $(BUILD_DIR)/main.o \
       $(BUILD_DIR)/render.o \
       $(BUILD_DIR)/gl_render.o \
       $(BUILD_DIR)/util.o \
       $(BUILD_DIR)/menu.o \
       $(BUILD_DIR)/input.o \
       $(BUILD_DIR)/sprite.o \
       $(BUILD_DIR)/character.o \
       $(BUILD_DIR)/metadata.o \
       $(BUILD_DIR)/font.o

ifeq ($(strip $(LDLIBS)),)
	# fallback if pkg-config is not available or does not provide flags
	LDLIBS=-lSDL2 # provide alternative linker flags
endif

.PHONY: all run clean fresh setup install uninstall

#default target
all: game
	@echo "MAKEFILE: start target: all"

#create build dir
$(BUILD_DIR):
	@echo "MAKEFILE: start target: '@(BUILD_DIR)'"
	mkdir -p $@

#link exe
game: $(OBJS)
	@echo "MAKEFILE: start target: game"
	$(CXX) $(LDFLAGS) $(OBJS) $(LDLIBS) -o $@

#run exe
run: game
	@echo "MAKEFILE: start target: run"
	./game

#clean build artifacts
clean:
	@echo "MAKEFILE: start target: clean"
	@echo "MAKEFILE: Deleting old exe and build dir..."
	rm -fv ./game
	rm -rfv $(BUILD_DIR)

#clean and build sequentially
fresh:
	$(MAKE) clean
	$(MAKE) -j$(JOBS) all
	$(MAKE) run

#compile all sources
$(BUILD_DIR)/%.o: $(SRC_DIR)/%.cpp $(HEADERS) | $(BUILD_DIR)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -c $< -o $@

#compile sources
#$(BUILD_DIR)/main.o: $(SRC_DIR)/main.cpp $(HEADERS) | $(BUILD_DIR)
#	$(CXX) $(CXXFLAGS) -c $< $(shell pkg-config --cflags sdl2) -o $@
#
#$(BUILD_DIR)/render.o: $(SRC_DIR)/render.cpp $(HEADERS) | $(BUILD_DIR)
#	$(CXX) $(CXXFLAGS) -c $< $(shell pkg-config --cflags sdl2) -o $@
#
#$(BUILD_DIR)/gl_render.o: $(SRC_DIR)/gl_render.cpp $(HEADERS) | $(BUILD_DIR)
#	$(CXX) $(CXXFLAGS) -c $< $(shell pkg-config --cflags sdl2) -o $@
#
#$(BUILD_DIR)/util.o: $(SRC_DIR)/util.cpp $(HEADERS) | $(BUILD_DIR)
#	$(CXX) $(CXXFLAGS) -c $< $(shell pkg-config --cflags sdl2) -o $@
#
#$(BUILD_DIR)/menu.o: $(SRC_DIR)/menu.cpp $(HEADERS) | $(BUILD_DIR)
#	$(CXX) $(cxxflags) -c $< $(shell pkg-config --cflags sdl2) -o $@
#
#$(BUILD_DIR)/input.o: $(SRC_DIR)/input.cpp $(HEADERS) | $(BUILD_DIR)
#	$(CXX) $(CXXFLAGS) -c $< $(shell pkg-config --cflags sdl2) -o $@
#
#$(BUILD_DIR)/sprite.o: $(SRC_DIR)/sprite.cpp $(HEADERS) | $(BUILD_DIR)
#	$(CXX) $(CXXFLAGS) -c $< $(shell pkg-config --cflags sdl2) -o $@
#
#$(BUILD_DIR)/character.o: $(SRC_DIR)/character.cpp $(HEADERS) | $(BUILD_DIR)
#	$(CXX) $(CXXFLAGS) -c $< $(shell pkg-config --cflags sdl2) -o $@
#
#$(BUILD_DIR)/font.o: $(SRC_DIR)/font.cpp $(HEADERS) | $(BUILD_DIR)
#	$(CXX) $(CXXFLAGS) -c $< $(SRC_DIR)/font.cpp $(shell pkg-config --cflags sdl2) -o $@
#
#$(BUILD_DIR)/metadata.o: $(SRC_DIR)/metadata.cpp $(HEADERS) | $(BUILD_DIR)
#	$(CXX) $(CXXFLAGS) -c $< $(SRC_DIR)/metadata.cpp $(shell pkg-config --cflags sdl2) -o $@

#misc
setup:
	bash setup.sh

install:
	mkdir -p /tmp/metadata-fetcher/
	cp -v game /tmp/metadata-fetcher/game

uninstall:
	rm -rfv /tmp/metadata-fetcher/
