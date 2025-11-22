FLEX_DIR = ./flex
BISON_DIR = ./bison

all: $(FLEX_DIR)/lexer.cpp $(BISON_DIR)/parser.cpp

$(FLEX_DIR)/lexer.cpp: lexer.l
	flex --outfile=$(FLEX_DIR)/lexer.cpp --header-file=$(FLEX_DIR)/lexer.hpp lexer.l

$(BISON_DIR)/parser.cpp: parser.y lexer.l 
	bison --output=$(BISON_DIR)/parser.cpp --defines=$(BISON_DIR)/parser.hpp parser.y

clean:
	rm ./flex/lexer.cpp ./flex/lexer.hpp ./bison/parser.cpp ./bison/parser.hpp
