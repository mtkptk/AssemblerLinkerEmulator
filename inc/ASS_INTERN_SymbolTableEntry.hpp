#pragma once

#include <stdint.h>
#include <string>
#include <iostream>
#include <vector>

enum SymbolType {
    LABEL_TYPE, SECTION_TYPE, UNKNOWN_TYPE
};

class ASS_INTERN_SymbolTableEntry {
public:
  ASS_INTERN_SymbolTableEntry(const std::string& symbol_name,  //Ljudski naziv simbola
                  int32_t value,                         //Vrednost simbola (npr. adresa)  
                  uint32_t size,                          //Velicina simbola [u bajtovima]                      
                  bool global,                            //Da li je simbol globalan ili lokalni    
                  SymbolType type,                        //Tip simbola (npr. LABEL, SECTION)  
                  const std::string& section,             //Naziv sekcije kojoj simbol pripada (ako je relevantno)  
                  bool is_defined = false                 //Da li je simbol definisan
                )           

    : symbol_name(symbol_name), symbol_value(value), symbol_size(size), is_global(global), symbol_type(type), section_name(section), is_defined(is_defined) {}

  // Getters
  const std::string& getName() const { return symbol_name; }
  int32_t getValue() const { return symbol_value; }
  uint32_t getSize() const { return symbol_size; }
  bool isGlobal() const { return is_global; }
  bool isDefined() const { return is_defined; }
  SymbolType getType() const { return symbol_type; }
  const std::string& getSectionName() const { return section_name; }
  std::vector<uint8_t>& getSectionCode() { return section_code; }
  const std::vector<uint8_t>& getSectionCode() const { return section_code; } // Added const version for read-only access

  // Setters
  void setName(const std::string& name) { symbol_name = name; }
  void setValue(uint32_t value) { symbol_value = value; }
  void setSize(uint32_t size) { symbol_size = size; }
  void setGlobal(bool global) { is_global = global; }
  void setType(SymbolType type) { symbol_type = type; }
  void setSectionName(const std::string& section) { section_name = section; }
  void setSectionCode(const std::vector<uint8_t>& code) { section_code = code; }
  void setDefined(bool defined) { is_defined = defined; }

   
       // Data writing
  void writeByte(uint8_t byte);
  void writeWord(uint32_t word);
  void writeBytes(const std::vector<uint8_t>& bytes);

  static std::vector<uint8_t> rewrite_in_little_endian(uint32_t word);
                 
protected:
  std::string symbol_name;
  int32_t    symbol_value;
  int32_t    symbol_size;
  bool        is_global;
  bool        is_defined;
  SymbolType  symbol_type;
  std::string section_name;
  std::vector<uint8_t> section_code;    //Ne posotji za LABEL_TYPE, samo za SECTION_TYPE
};
