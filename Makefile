CXX = g++
# Use sdl2-config to get the correct include paths and library flags
SDL2_CFLAGS := $(shell sdl2-config --cflags)
SDL2_LDFLAGS := $(shell sdl2-config --libs)

CXXFLAGS = -std=c++17 -Wall -Wextra -O2 $(SDL2_CFLAGS)
LDFLAGS = $(SDL2_LDFLAGS) -lm

TARGET = graviton
SOURCES = main.cpp
OBJECTS = $(SOURCES:.cpp=.o)

all: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CXX) $(OBJECTS) -o $@ $(LDFLAGS)

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

run: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(OBJECTS) $(TARGET)

install-deps:
	# Check if brew is installed, otherwise warn
	@if command -v brew >/dev/null 2>&1; then \
		echo "Installing SDL2 via Homebrew..."; \
		brew install sdl2; \
	else \
		echo "Homebrew not found. Please install SDL2 manually."; \
	fi

.PHONY: all run clean install-deps
