# Makefile for building the assembler

CXX := g++
CXXFLAGS := -Wall -Wextra -std=c++17 -I../inc -I../misc/bison -I../misc/flex
SRC_DIR := ../src
INC_DIR := ../inc
OBJ_DIR := ../out
TARGET := ../out/assembler
LINKER_TARGET := ../out/linker
BISON_DIR := ../misc/bison
FLEX_DIR := ../misc/flex

# Find all .cpp files in SRC_DIR
SRCS := $(wildcard $(SRC_DIR)/*.cpp)
# Add generated parser and lexer files
GENERATED_SRCS := $(BISON_DIR)/parser.cpp $(FLEX_DIR)/lexer.cpp
ALL_SRCS := $(SRCS) $(GENERATED_SRCS)

OBJS := $(patsubst $(SRC_DIR)/%.cpp,$(OBJ_DIR)/%.o,$(SRCS))
GENERATED_OBJS := $(OBJ_DIR)/parser.o $(OBJ_DIR)/lexer.o
ALL_OBJS := $(OBJS) $(GENERATED_OBJS)

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(ALL_OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $^

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.cpp | $(OBJ_DIR)
	$(CXX) $(CXXFLAGS) -c $< -o $@

# Rules for generated files
$(OBJ_DIR)/parser.o: $(BISON_DIR)/parser.cpp | $(OBJ_DIR)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(OBJ_DIR)/lexer.o: $(FLEX_DIR)/lexer.cpp | $(OBJ_DIR)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(OBJ_DIR):
	mkdir -p $(OBJ_DIR)

assembler:
	g++ -std=c++17 -I../inc -I../misc/bison -I../misc/flex -o ../out/assembler ../src/Assembler.cpp ../src/ASS_INTERN_Symbol_table_entry.cpp ../misc/bison/parser.cpp ../misc/flex/lexer.cpp

linker:
	g++ -std=c++17 -I../inc -o ../out/linker ../src/Linker.cpp

emulator:
	g++ -std=c++17 -I../inc -o ../out/emulator ../src/Emulator.cpp

clean:
	rm -rf $(OBJ_DIR) $(TARGET)