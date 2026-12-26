CXX      = g++
CXXFLAGS = -std=c++17 -O3 -fopenmp -Wall -Wextra -Wpedantic -Iinclude
LDFLAGS  = -fopenmp

SRCS = $(wildcard src/*.cpp)
OBJS = $(SRCS:.cpp=.o)
EXEC = bin/app

all: $(EXEC)

$(EXEC): $(OBJS) | bin
	$(CXX) $(OBJS) -o $(EXEC) $(LDFLAGS)

bin:
	mkdir -p bin

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(EXEC)