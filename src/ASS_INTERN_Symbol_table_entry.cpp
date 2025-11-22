#include <vector>
#include <ostream>
#include "../inc/ASS_INTERN_SymbolTableEntry.hpp"

void ASS_INTERN_SymbolTableEntry::writeByte(uint8_t byte){
  this->section_code.push_back(byte);
}

void ASS_INTERN_SymbolTableEntry::writeWord(uint32_t  word){
  std::vector<uint8_t> bytes;
  bytes.push_back(static_cast<uint8_t>((word >> 24) & 0xFF));
  bytes.push_back(static_cast<uint8_t>((word >> 16) & 0xFF));
  bytes.push_back(static_cast<uint8_t>((word >> 8) & 0xFF));
  bytes.push_back(static_cast<uint8_t>((word >> 0) & 0xFF));
  this->section_code.insert(this->section_code.end(), bytes.begin(), bytes.end());
}
void ASS_INTERN_SymbolTableEntry::writeBytes(const std::vector<uint8_t>& bytes){
  this->section_code.insert(this->section_code.end(), bytes.begin(), bytes.end());
}

std::vector<uint8_t> ASS_INTERN_SymbolTableEntry::rewrite_in_little_endian(uint32_t word){
  std::vector<uint8_t> result;
  result.push_back(static_cast<uint8_t>(word & 0xFF));
  result.push_back(static_cast<uint8_t>((word >> 8) & 0xFF));
  result.push_back(static_cast<uint8_t>((word >> 16) & 0xFF));
  result.push_back(static_cast<uint8_t>((word >> 24) & 0xFF));
  return result;
}