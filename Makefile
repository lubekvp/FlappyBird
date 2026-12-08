CXX := g++
CXXFLAGS := -std=c++20 -O2 -Wall -Wextra -Wpedantic
LDFLAGS := -ldl -pthread

TARGET := flappy_bird
SRCS := src/main.cpp src/game.cpp
HDRS := src/sdl2_loader.hpp src/canvas.hpp src/sprites.hpp src/audio.hpp src/game.hpp

.PHONY: all run test clean

all: $(TARGET)

$(TARGET): $(SRCS) $(HDRS)
	$(CXX) $(CXXFLAGS) $(SRCS) -o $(TARGET) $(LDFLAGS)

run: $(TARGET)
	./$(TARGET)

test: $(TARGET)
	./$(TARGET) --test

clean:
	rm -f $(TARGET)
