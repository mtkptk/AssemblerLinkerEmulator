#pragma once

#include <string>
#include <vector>
#include <map>
#include <memory>
#include <tuple>

#include "./COMMON_MataFileStructure.hpp"
#include "./LD_INTERN_SymbolTableEntry.hpp"
#include "./ASS_INTERN_SymbolTableEntry.hpp"
#include "./ASS_INTERN_RelocTableEntry.hpp"
#include "./LD_INTERN_RelocTableEntry.hpp"

typedef std::vector<uint8_t> code_allMATA_type;
typedef std::vector<char> nameTableMATA_type;
typedef std::vector<SymbolTableEntryMATA> symbolTableMATA_type;
typedef std::vector<RelocationTableEntryMATA> relocationTableMATA_type;

typedef std::vector<ASS_INTERN_SymbolTableEntry> OLD_symbolTable_type;

class Linker{
  private:
    std::vector<MiniHeaderMATA> ALL_headers;
    std::vector<code_allMATA_type> ALL_code_allMATA;
    std::vector<nameTableMATA_type> ALL_nameTableMATA;
    std::vector<symbolTableMATA_type> ALL_symbolTableMATA;
    std::vector<relocationTableMATA_type> ALL_relocationTableMATA;

    std::map<int32_t, std::string> index_to_filenames;

    std::vector<LD_INTERN_SymbolTableEntry> symbolTable;
    std::vector<LD_INTERN_SymbolTableEntry> old_symbolTable;
    std::vector<LD_INTERN_RelocTableEntry> old_relocationTable;
    std::vector<LD_INTERN_RelocTableEntry> relocationTable;

    std::vector<std::tuple<std::string, std::string, int32_t>> tuple_to_keep_track_of_joined_sections;

    void read_file(const std::string& fileName);
    void transfer_MATA_to_OLD_INTERN();
    void check_symbols_solveable();
    void check_multiple_definitions();
    void fix_belonging_section();
    void fix_belonging_section_reloc();
    void printLine_old_symbol_table();
    void printLine_old_relocation_table();
    void printLine_SymbolTable();
    void printLine_RelocationTable();

    void make_symbolTable();
    void make_relocationTable();
    void move_sections_if_overlapping(LD_INTERN_SymbolTableEntry& resized_entry);

    void resolve_relocations();

    std::vector<std::pair<std::string, uint32_t>> section_placements;

    void place_sections_where_needed(){
      for (auto& entry : section_placements) {
        const std::string& section_name = entry.first;
        uint32_t section_address = entry.second;

        for (auto& entry : this->symbolTable){
          if(entry.getType() != SymbolType::SECTION_TYPE) continue;
          if(entry.getName() == section_name){
            if(entry.getValue() == section_address) break;
            bool move_is_possible = true;
            for (auto& other_entry : this->symbolTable) {
              if (other_entry.getType() != SymbolType::SECTION_TYPE) continue;
              if (other_entry.getName() == section_name) continue;

              uint32_t other_start = other_entry.getValue();
              uint32_t other_end = other_start + other_entry.getSize()-1;
              uint32_t new_start = section_address;
              uint32_t new_end = section_address + entry.getSize()-1;

              if (!(new_end <= other_start || new_start >= other_end)) {
                move_is_possible = false;
                throw std::runtime_error("overlapping sections");
              }
            }
            if(move_is_possible){
              entry.setValue(section_address);
            }
        }
      }
    }
  }
    //Preparing output

    std::vector<uint8_t> code_allMATA_OUT;
    int code_size_so_far = 0;
    std::map<std::string, int> DIC_sectionCodeOffsets;

    void prepare_code_dump();

    std::vector<char> nameTableMATA_OUT;
    int name_table_size_so_far = 0;
    std::map<std::string, int> DIC_nameTableOffsets;

    void prepare_name_table_dump();

    std::vector<SymbolTableEntryMATA> symbolTableMATA_OUT;
    std::map<std::string, int> DIC_symbolTableOffsets;

    void prepare_symbol_table_dump();

    std::vector<RelocationTableEntryMATA> relocationTableMATA_OUT;

    void prepare_relocation_table_dump();

  public:

    void read_files(const std::vector<std::string>& fileNames);
    void dump_rawly_read_tables();
    void make_mata_executable(std::string outputFileName);
    void set_section_placements(std::vector<std::pair<std::string, uint32_t>> &section_placements) {
        this->section_placements = section_placements;
    };
    void make_hex_file(const std::string& outputFileName);
  };
