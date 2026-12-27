CXX          = g++
CXXFLAGS     = -std=c++17 -O3 -fopenmp -Wall -Wextra -Wpedantic -Iinclude
LDFLAGS      = -fopenmp -pthread

RAYLIB_DIR   = lib/raylib
VISUAL_INCS  = -I$(RAYLIB_DIR)/include
VISUAL_FLAGS = -L$(RAYLIB_DIR)/lib -lraylib -lGL -lm -lpthread -ldl -lrt -lX11

ALL_SRCS    = $(wildcard src/*.cpp)
COMMON_SRCS = $(filter-out src/main.cpp src/visual.cpp src/benchmark.cpp,$(ALL_SRCS))

APP_SRCS     = $(COMMON_SRCS) src/benchmark.cpp src/main.cpp
APP_OBJS     = $(patsubst src/%.cpp,build/app/%.o,$(APP_SRCS))
EXEC_APP     = bin/app

VISUAL_SRCS  = $(COMMON_SRCS) src/visual.cpp
VISUAL_OBJS  = $(patsubst src/%.cpp,build/visual/%.o,$(VISUAL_SRCS))
EXEC_VISUAL  = bin/visual

.PHONY: all visual clean

all: $(EXEC_APP)

visual: $(EXEC_VISUAL)

$(EXEC_APP): $(APP_OBJS) | bin
	$(CXX) $(APP_OBJS) -o $(EXEC_APP) $(LDFLAGS)

$(EXEC_VISUAL): $(VISUAL_OBJS) | bin
	$(CXX) $(VISUAL_OBJS) -o $(EXEC_VISUAL) $(LDFLAGS) $(VISUAL_FLAGS)

build/app/%.o: src/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@

build/visual/%.o: src/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $(VISUAL_INCS) -c $< -o $@

bin:
	mkdir -p bin

clean:
	rm -rf build $(EXEC_APP) $(EXEC_VISUAL) src/*.o