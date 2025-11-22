#pragma once

#include <stdint.h>
#include <string>
#include <iostream>
#include <vector>

#include "./ASS_INTERN_SymbolTableEntry.hpp"


class LD_INTERN_SymbolTableEntry : public ASS_INTERN_SymbolTableEntry {
public:
  LD_INTERN_SymbolTableEntry(const std::string& symbol_name,
                 const std::string& file_origin,
                 int32_t old_value,
                 uint32_t size,
                 bool global,
                 SymbolType type,
                 const std::string& section,
                 bool is_defined = false,
                bool is_global = false)
    : ASS_INTERN_SymbolTableEntry(symbol_name, old_value, size, global, type, section, is_defined),
      file_origin(file_origin), symbol_value_new(0) {
        this->is_global = is_global;
      }

protected:
  std::string file_origin;
  int32_t old_entry;
  int32_t symbol_value_new;

  public:
    const std::string& getFileOrigin() const {
      return file_origin;
    }

    void setFileOrigin(const std::string& origin) {
      file_origin = origin;
    }

    int32_t getSymbolValueNew() const {
      return symbol_value_new;
    }

    void setSymbolValueNew(int32_t value) {
      symbol_value_new = value;
    }
    int32_t getOldEntry() const {
      return old_entry;
    }

    void setOldEntry(int32_t value) {
      old_entry = value;
    }
};
