# Makefile - pokemon_2 (C++17 + OpenGL 2.1 + GLUT)
#
#   make        compila e gera ./pokemon_2
#   make run    compila e executa
#   make clean  apaga build/ e o executável
#
# Dependências (Ubuntu/Debian): sudo apt install build-essential freeglut3-dev libglu1-mesa-dev

CXX      ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall
CPPFLAGS += -Iexternal -Isrc -MMD -MP
LDLIBS   ?= -lGL -lGLU -lglut -lm

TARGET := pokemon_2
SRCS   := $(shell find src -name '*.cpp')
OBJS   := $(patsubst src/%.cpp,build/%.o,$(SRCS))
DEPS   := $(OBJS:.o=.d)

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CXX) $(OBJS) -o $@ $(LDLIBS)

build/%.o: src/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -c $< -o $@

# cgltf.h e stb_image.h geram muitos avisos; não são código nosso
build/external_impl.o: CXXFLAGS += -w

run: $(TARGET)
	./$(TARGET)

clean:
	rm -rf build $(TARGET)

-include $(DEPS)

.PHONY: all run clean
