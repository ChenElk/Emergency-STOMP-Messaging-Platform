# Compiler and Flags
CXX = g++
CXXFLAGS = -g -Wall -Weffc++ -std=c++11 -Iinclude
LDFLAGS = -lpthread

# Directories and Targets
SRC_DIR = src
BIN_DIR = bin
TARGET = $(BIN_DIR)/StompEMIClient

# Object Files
OBJS = $(BIN_DIR)/ConnectionHandler.o \
       $(BIN_DIR)/event.o \
       $(BIN_DIR)/StompClient.o \
       $(BIN_DIR)/StompProtocol.o

# Default target (build only, do not run)
all: build

# Ensure bin directory exists and build target
build: $(BIN_DIR) $(TARGET)

$(BIN_DIR):
	mkdir -p $(BIN_DIR)

# Link the executable
$(TARGET): $(OBJS)
	$(CXX) -o $@ $(OBJS) $(LDFLAGS)

# Compile individual source files
$(BIN_DIR)/%.o: $(SRC_DIR)/%.cpp
	$(CXX) $(CXXFLAGS) -c -o $@ $<

# Run the compiled program
run: build
	./$(TARGET)

# Run with Valgrind for memory checking
valgrind: build
	valgrind --leak-check=full --show-leak-kinds=all --track-origins=yes ./$(TARGET)

# Clean build artifacts
clean:
	rm -rf $(BIN_DIR)

.PHONY: all build run valgrind clean