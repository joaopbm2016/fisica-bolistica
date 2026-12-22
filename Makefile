CXX := g++

CXXFLAGS := -std=c++17 -Wall -Wextra -pedantic

SOURCE := main.c++
TARGET := wind.exe
FLUID_SOURCE := main-fluid.c++
FLUID_TARGET := fluid.exe

RAYLIB_CFLAGS := $(shell pkg-config --cflags raylib)
RAYLIB_LIBS := $(shell pkg-config --libs raylib)

all: $(TARGET)

$(TARGET): $(SOURCE)
	$(CXX) $(CXXFLAGS) $(RAYLIB_CFLAGS) $(SOURCE) -o $(TARGET) $(RAYLIB_LIBS)

$(FLUID_TARGET): $(FLUID_SOURCE)
	$(CXX) $(CXXFLAGS) $(RAYLIB_CFLAGS) $(FLUID_SOURCE) -o $(FLUID_TARGET) $(RAYLIB_LIBS)

run: $(TARGET)
	./$(TARGET)

fluid: $(FLUID_TARGET)

run-fluid: $(FLUID_TARGET)
	./$(FLUID_TARGET)

clean:
	rm -f $(TARGET) $(FLUID_TARGET)

.PHONY: all run fluid run-fluid clean