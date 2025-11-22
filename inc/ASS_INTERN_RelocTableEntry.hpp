#pragma once

#include <string>
#include <stdint.h>

// Internal relocation types for easier assembler use
enum RelocationType {
    RELOC_ABSOLUTE,     // Direct address replacement
    RELOC_PC_RELATIVE,  // PC-relative (for jumps/calls)
    RELOC_SECTION_REL,  // Relative to section start
    RELOC_SYMBOL_REL,    // Relative to symbol
    RELOC_MUST_BE_LESS_THAN_12_BIT
};

class ASS_INTERN_RelocTableEntry {
public:
    ASS_INTERN_RelocTableEntry(const std::string& symbolName,
                                const std::string& sectionName,
                                uint32_t offset,
                                RelocationType type,
                                int32_t addend = 0)
        : symbol_name(symbolName), 
          section_name(sectionName),
          reloc_offset(offset),
          reloc_type(type),
          reloc_addend(addend) {}

    // Getters
    const std::string& getSymbolName() const { return symbol_name; }
    const std::string& getSectionName() const { return section_name; }
    uint32_t getOffset() const { return reloc_offset; }
    RelocationType getType() const { return reloc_type; }
    int32_t getAddend() const { return reloc_addend; }

    // Setters
    void setSymbolName(const std::string& name) { symbol_name = name; }
    void setSectionName(const std::string& section) { section_name = section; }
    void setOffset(uint32_t offset) { reloc_offset = offset; }
    void setType(RelocationType type) { reloc_type = type; }
    void setAddend(int32_t addend) { reloc_addend = addend; }

    // Helper methods
    bool isPCRelative() const { return reloc_type == RELOC_PC_RELATIVE; }
    bool isAbsolute() const { return reloc_type == RELOC_ABSOLUTE; }

protected:
    std::string symbol_name;      // Name of symbol to relocate (e.g., "main", "printf")
    std::string section_name;     // Which section this relocation belongs to (e.g., ".text")
    uint32_t reloc_offset;        // Offset within section where to apply relocation
    RelocationType reloc_type;    // How to calculate the relocation
    int32_t reloc_addend;         // Value to add during relocation
};
