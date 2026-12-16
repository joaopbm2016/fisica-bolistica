CXX := g++

CXXFLAGS := -std=c++17 -Wall -Wextra -pedantic

SOURCE := main.c++
TARGET := wind.exe

RAYLIB_CFLAGS := $(shell pkg-config --cflags raylib)
RAYLIB_LIBS := $(shell pkg-config --libs raylib)

all: $(TARGET)

$(TARGET): $(SOURCE)
	$(CXX) $(CXXFLAGS) $(RAYLIB_CFLAGS) $(SOURCE) -o $(TARGET) $(RAYLIB_LIBS)

run: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(TARGET)