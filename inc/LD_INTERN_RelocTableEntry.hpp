#pragma once

#include "./ASS_INTERN_RelocTableEntry.hpp"

class LD_INTERN_RelocTableEntry : public ASS_INTERN_RelocTableEntry
{
public:
  LD_INTERN_RelocTableEntry(const std::string &symbol_name, const std::string &section_name, int offset, RelocationType type, int addend)
      : ASS_INTERN_RelocTableEntry(symbol_name, section_name, offset, type, addend)
  {
  }
  const std::string &getFileOrigin() const
  {
    return file_origin;
  }

  void setFileOrigin(const std::string &origin)
  {
    file_origin = origin;
  }

protected:
  std::string file_origin;
};
