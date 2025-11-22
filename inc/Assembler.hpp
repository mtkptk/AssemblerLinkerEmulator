#pragma once

#include <string>
#include <vector>
#include <map>

#include "../misc/bison/parser.hpp"
#include "./ASS_INTERN_SymbolTableEntry.hpp"
#include "./ASS_INTERN_RelocTableEntry.hpp"
#include "./COMMON_MataFileStructure.hpp"

using namespace std;

extern int yyparse();

class Assembler
{
public:
  Assembler() : symbolTable(), parsedSymbols(), parsedLiterals() {}

  void ADD_LABEL(const string &labelName);

  // Directives:
  void GLOBAL_DIRECTIVE();
  void EXTERN_DIRECTIVE();
  void SECTION_DIRECTIVE(const string &sectionName);
  void SKIP_DIRECTIVE(const uint32_t literalValue);
  void WORD_DIRECTIVE();
  void END_DIRECTIVE();

  // Instructions:
  void HALT_INSTRUCTION();
  void INT_INSTRUCTION();
  void IRET_INSTRUCTION();
  void CALL_LITERAL_INSTRUCTION(uint32_t literalValue);
  void CALL_SYMBOL_INSTRUCTION(const string &symbolName);
  void RET_INSTRUCTION();
  void JMP_LITERAL_INSTRUCTION(uint32_t literalValue);
  void JMP_SYMBOL_INSTRUCTION(const string &symbolName);
  void BEQ_LITERAL_INSTRUCTION(const uint32_t REG_1, const uint32_t REG_2, const int32_t literalValue);
  void BEQ_SYMBOL_INSTRUCTION(const uint32_t REG_1, const uint32_t REG_2, const string &symbolName);
  void BNE_LITERAL_INSTRUCTION(const uint32_t REG_1, const uint32_t REG_2, const int32_t literalValue);
  void BNE_SYMBOL_INSTRUCTION(const uint32_t REG_1, const uint32_t REG_2, const string &symbolName);
  void BGT_LITERAL_INSTRUCTION(const uint32_t REG_1, const uint32_t REG_2, const int32_t literalValue);
  void BGT_SYMBOL_INSTRUCTION(const uint32_t REG_1, const uint32_t REG_2, const string &symbolName);
  void PUSH_INSTRUCTION(const uint32_t REG);
  void POP_INSTRUCTION(const uint32_t REG);
  void XCHG_INSTRUCTION(const uint32_t REG_SRC, const uint32_t REG_DST);
  void ADD_INSTRUCTION(const uint32_t REG_SRC, const uint32_t REG_DST);
  void SUB_INSTRUCTION(const uint32_t REG_SRC, const uint32_t REG_DST);
  void MUL_INSTRUCTION(const uint32_t REG_SRC, const uint32_t REG_DST);
  void DIV_INSTRUCTION(const uint32_t REG_SRC, const uint32_t REG_DST);
  void NOT_INSTRUCTION(const uint32_t REG);
  void AND_INSTRUCTION(const uint32_t REG_SRC, const uint32_t REG_DST);
  void OR_INSTRUCTION(const uint32_t REG_SRC, const uint32_t REG_DST);
  void XOR_INSTRUCTION(const uint32_t REG_SRC, const uint32_t REG_DST);
  void SHL_INSTRUCTION(const uint32_t REG_SRC, const uint32_t REG_DST);
  void SHR_INSTRUCTION(const uint32_t REG_SRC, const uint32_t REG_DST);
  void LD_LITERAL_DIRECT_INSTRUCTION(const uint32_t REG, const int32_t literalValue);
  void LD_SYMBOL_DIRECT_INSTRUCTION(const uint32_t REG, const string &symbolName);
  void LD_LITERAL_INDIRECT_INSTRUCTION(const uint32_t REG, const int32_t literalValue);
  void LD_SYMBOL_INDIRECT_INSTRUCTION(const uint32_t REG, const string &symbolName);
  void LD_REGISTER_DIRECT_INSTRUCTION(const uint32_t REG_DST, const uint32_t REG_SRC);
  void LD_REGISTER_INDIRECT_INSTRUCTION(const uint32_t REG_DST, const uint32_t REG_SRC);
  void LD_REGISTER_INDIRECT_DISP_LITERAL_INSTRUCTION(const uint32_t REG_DST, const uint32_t REG_SRC, const int32_t literalValue);
  void LD_REGISTER_INDIRECT_DISP_SYMBOL_INSTRUCTION(const uint32_t REG_DST, const uint32_t REG_SRC, const string &symbolName);

  void ST_LITERAL_INSTRUCTION(const uint32_t REG, const int32_t literalValue);
  void ST_SYMBOL_INSTRUCTION(const uint32_t REG, const string &symbolName);
  void ST_LITERAL_INDIRECT_INSTRUCTION(const uint32_t REG_SRC, const int32_t literalValue);
  void ST_SYMBOL_INDIRECT_INSTRUCTION(const uint32_t REG_SRC, const string &symbolName);
  void ST_REGISTER_DIRECT_INSTRUCTION(const uint32_t REG_DST, const uint32_t REG_SRC);
  void ST_REGISTER_INDIRECT_INSTRUCTION(const uint32_t REG_DST, const uint32_t REG_SRC);
  void ST_REGISTER_INDIRECT_DISP_LITERAL_INSTRUCTION(const uint32_t REG_DST, const uint32_t REG_SRC, const int32_t literalValue);
  void ST_REGISTER_INDIRECT_DISP_SYMBOL_INSTRUCTION(const uint32_t REG_DST, const uint32_t REG_SRC, const string &symbolName);

  void CSRRD_INSTRUCTION(const uint32_t CSR, const uint32_t REG);
  void CSRWR_INSTRUCTION(const uint32_t REG, const uint32_t CSR);
  // Parse:
  void parse(const string &fileName, const string &outputFileName = "output.o");

  void parseSymbol(const string &input)
  {
    parsedSymbols.push_back(input);
  }
  void parseLiteral(const int32_t input)
  {
    parsedLiterals.push_back(input);
  }
  void flushParsedSymbols()
  {
    parsedSymbols.clear();
  }
  void flushParsedLiterals()
  {
    parsedLiterals.clear();
  }

  void writeByte(uint8_t byte)
  {
    if (currentSection != "UNKNOWN")
    {
      for (auto &entry : symbolTable)
      {
        if (entry.getName() == currentSection && entry.getType() == SECTION_TYPE)
        {
          entry.writeByte(byte);
        }
      }
      locationCounter += 1;
    }
  }
  void writeWord(uint32_t word)
  {
    if (currentSection != "UNKNOWN")
    {
      for (auto &entry : symbolTable)
      {
        if (entry.getName() == currentSection && entry.getType() == SECTION_TYPE)
        {
          entry.writeWord(word);
        }
      }
      locationCounter += 4;
    }
  }
  static vector<uint8_t> send_uint32_to_little_endian(uint32_t word)
  {
    return ASS_INTERN_SymbolTableEntry::rewrite_in_little_endian(word);
  }
  void writeBytes(const vector<uint8_t> &bytes)
  {
    if (currentSection != "UNKNOWN")
    {
      for (auto &entry : symbolTable)
      {
        if (entry.getName() == currentSection && entry.getType() == SECTION_TYPE)
        {
          entry.writeBytes(bytes);
        }
      }
      locationCounter += bytes.size();
    }
  }

private:
  vector<ASS_INTERN_SymbolTableEntry> symbolTable;
  vector<ASS_INTERN_RelocTableEntry> relocationTable;

  void symbolTableWriteLine() const;
  void relocationTableWriteLine() const;
  void codeWriteLine() const;
  void patch_relocations();

  // Alati za pravljenje fajla:

  vector<uint8_t> code_allMATA;
  int code_size_so_far = 0;
  map<string, int> DIC_sectionCodeOffsets;

  void prepare_code_dump()
  {
    code_allMATA.clear();
    for (const auto &entry : symbolTable)
    {
      if (entry.getType() == SymbolType::SECTION_TYPE)
      {
        const auto &sectionCode = entry.getSectionCode();
        code_allMATA.insert(code_allMATA.end(), sectionCode.begin(), sectionCode.end());
        DIC_sectionCodeOffsets[entry.getName()] = code_size_so_far;
        code_size_so_far += sectionCode.size();
      }
    }
  }

  vector<char> nameTableMATA;
  int name_table_size_so_far = 0;
  map<string, int> DIC_nameTableOffsets;

  void prepare_name_table_dump()
  {
    nameTableMATA.clear();

    for (const auto &entry : symbolTable)
    {
      for (const char &c : entry.getName())
      {
        nameTableMATA.push_back(c);
      }
      nameTableMATA.push_back('\0'); // Null-terminate each string
      DIC_nameTableOffsets[entry.getName()] = name_table_size_so_far;
      name_table_size_so_far += entry.getName().size() + 1; // +1 for null terminator
    }
  }

  vector<SymbolTableEntryMATA> symbolTableMATA;
  map<string, int> DIC_symbolTableOffsets;

  void prepare_symbol_table_dump()
  {
    symbolTableMATA.clear();
    int index = 0;
    for (const auto &entry : symbolTable)
    {
      int isDefined = entry.isDefined() ? 1 : 0;
      int isGLobal = entry.isGlobal() ? 1 : 0;
      symbolTableMATA.push_back(
          SymbolTableEntryMATA{
              DIC_nameTableOffsets[entry.getName()],
              entry.getValue(),
              entry.getSize(),
              entry.getType(),
              -2,
              DIC_sectionCodeOffsets[entry.getSectionName()],
              isGLobal,
              isDefined});
      DIC_symbolTableOffsets[entry.getName()] = index++;
    }

    // Update SymbolTableEntry offsets
    for (auto &entry : symbolTableMATA)
    {
      if (entry.belonging_section == -2)
      {
        for (const auto &symbol : symbolTable)
        {
          if (DIC_nameTableOffsets[symbol.getName()] == entry.name_offset)
          {
            auto it = DIC_symbolTableOffsets.find(symbol.getSectionName());
            entry.belonging_section = (it != DIC_symbolTableOffsets.end()) ? it->second : -1;
            break;
          }
        }
      }
    }
  }

  vector<RelocationTableEntryMATA>
      relocationTableMATA;

  void prepare_relocation_table_dump()
  {
    relocationTableMATA.clear();
    for (const auto &entry : relocationTable)
    {
      relocationTableMATA.push_back(
          RelocationTableEntryMATA{
              DIC_symbolTableOffsets[entry.getSymbolName()],
              DIC_symbolTableOffsets[entry.getSectionName()],
              static_cast<int32_t>(entry.getOffset())});
    }
    for (const auto &entry : relocationTableMATA)
    {
      std::cout << "RelocationTableEntryMATA { target_symbol_index: " << entry.target_symbol_index
                << ", belonging_section: " << entry.belonging_section
                << ", offset_within_section: " << entry.offset_within_section << " }" << std::endl;
    }
  }

  void make_mini_elf_file(string outputFileName);

  string currentSection = "UNKNOWN";
  uint32_t locationCounter = 0;

  // Symbol and Literal Parsing Methods and Utility:
  vector<string> parsedSymbols;
  vector<int32_t> parsedLiterals;
};
