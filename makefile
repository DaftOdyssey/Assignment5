# Compiler
CXX = g++

# Compiler flags
CXXFLAGS = -Wall -Wextra -O2

# Linker flags
LDFLAGS = -lcurl

# Target executable
TARGET = assignment_5

# Source file
SRC = assignment_5.cpp

# Default target
all: $(TARGET)

$(TARGET): $(SRC)
	$(CXX) $(CXXFLAGS) -o $(TARGET) $(SRC) $(LDFLAGS)

# Clean build artifacts
clean:
	rm -f $(TARGET) *.out
