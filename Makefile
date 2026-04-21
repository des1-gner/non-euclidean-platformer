# Non-Euclidean Platformer — Build with no external dependencies
# Uses only macOS system frameworks (Cocoa + CoreGraphics)

CXX = clang++
CXXFLAGS = -std=c++17 -O2 -Wall -Wextra -Wno-deprecated-declarations
OBJCFLAGS = -fobjc-arc
FRAMEWORKS = -framework Cocoa -framework CoreGraphics
INCLUDES = -Isrc

SRC_MM = src/main.mm
SRC_CPP = src/font.cpp
TARGET = non_euclidean_platformer

.PHONY: all clean run

all: $(TARGET)

$(TARGET): $(SRC_MM) $(SRC_CPP) src/*.h
	$(CXX) $(CXXFLAGS) $(OBJCFLAGS) $(INCLUDES) $(FRAMEWORKS) $(SRC_MM) $(SRC_CPP) -o $(TARGET)

run: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(TARGET)
