### Overview

This project involves implementing **toolchain components (assembler, linker)** and an **emulator** for an abstract computer system. For the given architecture a (1) single-pass assembler, (2) architecture-independent linker, and (3) an interpretative emulator
have been implemented. The project is mainly written in C++, but flex and bison were used for lexical analysis and parsing. Architecture and other project specifications are listed in the uploaded .pdf document.

### 1. Assembler
Assembler uses .S files as na input and produces a object file output (in a very simplfiled, ELF-like format)

./assembler -o program_name.o program_name.s

### 2. Linker
Linker takes multiple (or singular) .o files as inputs, and. optionally, memory address for loading the program (via the -place=text@0x000000000) and produces as .hex file
./linker -hex -place=text@0x400000000 -o output.hex file1.o file2.o

### 3. Emulator
Takes a .hex file as an input and displays the values written in the registers after the program has halted.
./emulator output.hex

### Compiling
In order to run the project, you must first call the ./misc/makefile (with target all). Afterwards, call the ./makefile/makefile (with targets assembler, linker, and emulator in the three respective calls). Note to self: I should update the script in such a way that it's
enough to call just one makefile with target all.
