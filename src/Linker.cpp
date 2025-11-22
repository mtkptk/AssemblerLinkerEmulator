#include <fstream>
#include <cstring>
#include <iostream>
#include <string>
#include <algorithm>

#include "../inc/Linker.hpp"
#include "../inc/LD_INTERN_SymbolTableEntry.hpp"
#include "../inc/ASS_INTERN_RelocTableEntry.hpp"
#include "../inc/LD_INTERN_RelocTableEntry.hpp"
#include <iomanip>

using namespace std;

void Linker::move_sections_if_overlapping(LD_INTERN_SymbolTableEntry& resized_entry){
  for(auto& entry : this->symbolTable){
    //Posmatram samo sekcije
    if (entry.getType() != SymbolType::SECTION_TYPE) continue;
    //Ne razmatram sekcije koje ce se emitovati pre novoprosirene
    if (entry.getValue() + entry.getSize() <= resized_entry.getValue()) continue;
    //Ne razmatraj samog sebe
    if(entry.getName() == resized_entry.getName()) continue;

    if(resized_entry.getValue()+resized_entry.getSize() > entry.getValue()){
      // Calculate the delta by which to move the overlapping section
      int delta = resized_entry.getValue() + resized_entry.getSize() - entry.getValue();
      entry.setValue(entry.getValue() + delta);

      // Recursively move any further overlapping sections
      this->move_sections_if_overlapping(entry);
      return;
    }

  }
}

void Linker::make_symbolTable(){
  int location_counter = 0;

  //Prvo resavamo sekcije
  for(auto& symbol : this->old_symbolTable){
    //Ako nisi sekcija, izlaz
    if(symbol.getType() != SymbolType::SECTION_TYPE) continue;

    bool section_exists = false;

    for(auto& existing_symbol: this->symbolTable){
      //Da li je sekcija vec dodata?
      if(existing_symbol.getType() != SymbolType::SECTION_TYPE) continue;
      if(existing_symbol.getName() == symbol.getName()){
        section_exists = true;
        break;
      }
    }

    if(!section_exists){
      this->symbolTable.push_back(symbol);
      this->symbolTable.back().setValue(location_counter);
      this->tuple_to_keep_track_of_joined_sections.push_back(make_tuple(symbol.getName(), symbol.getFileOrigin(), 0));
      location_counter += symbol.getSize();
    } else {
      //Prosiri postojecu sekciju, i pomeri vrednosti svih ostalih za prosirenu.
      int new_size = symbol.getSize();
      LD_INTERN_SymbolTableEntry* existing_symbol = nullptr;

      for(auto& entry : this->symbolTable){
        if(entry.getType() != SymbolType::SECTION_TYPE) continue;
        if(entry.getName() == symbol.getName()){
          existing_symbol = &entry;
          break;
        }
      }

      existing_symbol->getSectionCode().insert(
        existing_symbol->getSectionCode().end(),
        symbol.getSectionCode().begin(),
        symbol.getSectionCode().end()
      );


      int old_size = existing_symbol->getSize();
      existing_symbol->setSize(old_size + new_size);

      this->tuple_to_keep_track_of_joined_sections.push_back(make_tuple(symbol.getName(), symbol.getFileOrigin(), old_size));

      //Move all sections that come after this one
      this->move_sections_if_overlapping(*existing_symbol);

    }

  }

  //Potom premestamo sekcije an lokacije koje vise zele
  this->place_sections_where_needed();

  //Potom resavamo simbole
  for(auto& symbol : this->old_symbolTable){
    //Ako je simbol definisan, samo cemo osveziti njegovu vrednost
    if(symbol.isDefined()){
      //Definisacu delta ofset, to je zbir svih velicina istoimenih sekcija kojoj simbol pripada
      int delta = 0;
      for(auto& section : this->old_symbolTable){
        if(section.getType() != SymbolType::SECTION_TYPE) continue;
        //Pronadjemo sekciju kojoj simbol pripada
        if(section.getName() == symbol.getSectionName()){
          if(section.getFileOrigin() != symbol.getFileOrigin()){
            delta += section.getSize();
          } else {
            symbol.setValue(symbol.getValue() + delta);
            delta = 0;
            break;
          }
        }
      }
      for(auto& section : this->symbolTable){
        if(section.getType() != SymbolType::SECTION_TYPE) continue;
        if(section.getName() == symbol.getSectionName()){
          symbol.setValue(symbol.getValue() + section.getValue());
        }
      }
      this->symbolTable.push_back(symbol);
    }
  }
}
void Linker::make_relocationTable(){
  //U novoj tabeli treba dodati apdejtovane offsete (to su bili offseti od pocetka sekcija nekada)
  for(auto& reloc : this->old_relocationTable){
    for(auto& druzina : this->tuple_to_keep_track_of_joined_sections){
      if(std::get<0>(druzina) == reloc.getSectionName() && std::get<1>(druzina) == reloc.getFileOrigin()){
        //cout << "PROVERA DUZINA: " << endl;
        //cout << "Naziv simbola: " << reloc.getSymbolName() << endl;
        //cout << "Pripadajuca sekcija: " << reloc.getSectionName() << endl;
        //cout << "Offset unutar sekcije: " << reloc.getOffset() << endl;
        //cout << "Pomeraj koji je sekcija dozivela do sad: " << std::get<2>(druzina) <<endl << endl;
        reloc.setOffset(reloc.getOffset() + std::get<2>(druzina));
        this->relocationTable.push_back(reloc);
      }
    }
  }
}


void Linker::fix_belonging_section()
{
  for(auto &symbol : this->old_symbolTable){
    int old_entry = stoi(symbol.getSectionName());
    string origin_file = symbol.getFileOrigin();

    for(auto &other_symbol: this->old_symbolTable){
      if(other_symbol.getOldEntry() == old_entry && other_symbol.getFileOrigin() == origin_file){
        symbol.setSectionName(other_symbol.getName());
      }
    }
  }
}
void Linker::fix_belonging_section_reloc()
{
  for(auto &reloc : this->old_relocationTable){
    int old_entry = stoi(reloc.getSectionName());
    string origin_file = reloc.getFileOrigin();

    for(auto &symbol : this->old_symbolTable){
      if(symbol.getOldEntry() == old_entry && symbol.getFileOrigin() == origin_file){
        reloc.setSectionName(symbol.getName());
      }
    }
  }
}

void Linker::check_multiple_definitions()
{
  //TODO: I DEFINISAN I GLOBALAN (nedostaje podatak o globalnosti) 
  for (size_t i = 0; i < this->old_symbolTable.size(); ++i)
  {
    const std::string &name = this->old_symbolTable[i].getName();
    bool isDefined = this->old_symbolTable[i].isDefined();
    bool isGlobal = this->old_symbolTable[i].isGlobal();
    if (isDefined && isGlobal)
    {
      for (size_t j = 0; j < this->old_symbolTable.size(); ++j)
      {
        if (i == j)
          continue;
        if (this->old_symbolTable[j].getName() == name && this->old_symbolTable[j].isDefined() && this->old_symbolTable[j].isGlobal())
        {
          throw std::runtime_error("Multiple definitions found for symbol: " + name);
        }
      }
    }
  }
}

void Linker::check_symbols_solveable()
{
  for (auto &symbol : this->old_symbolTable)
  {
    if (!symbol.isDefined() && symbol.getType() != SymbolType::SECTION_TYPE)
    {
      bool found_definition = false;
      const std::string &name = symbol.getName();

      for (const auto &other : this->old_symbolTable)
      {
        const std::string &other_name = other.getName();
        if (other_name == name && other.isDefined())
        {
          found_definition = true;
          break;
        }
      }
      if (!found_definition)
      {
        throw std::runtime_error("No definition for symbol " + name);
      }
    }
  }
}

void Linker::transfer_MATA_to_OLD_INTERN()
{
  for (int file_iterator = 0; file_iterator < this->ALL_headers.size(); ++file_iterator)
  {
    // Razresavanje Tabele Naziva
    map<int32_t, string> nameTableOffsets;
    int32_t current_name_start = 0;
    int32_t counter = 0;
    string name = "";
    for (const auto &c : this->ALL_nameTableMATA[file_iterator])
    {
      if (c != '\0')
      {
        name += c;
      }
      else
      {
        nameTableOffsets[current_name_start] = name; // makes a copy, so clearing 'name' is safe
        name.clear();
        current_name_start = counter + 1; // next name starts after the null terminator
      }
      counter++;
    }
    // Razresavanje Tabele Simbola
    uint32_t entry_number_in_old_symbolTable = 0;
    for (const auto &symbol : this->ALL_symbolTableMATA[file_iterator])
    {
      string symbol_name = nameTableOffsets[symbol.name_offset];
      int32_t old_value = symbol.value;
      uint32_t size = symbol.size;
      SymbolType type = symbol.type;
      int belonging_section = symbol.belonging_section;
      int code_offset_in_elf_file = symbol.code_offset_in_elf_file;
      bool defined = symbol.isDefined == 1 ? true : false;

      this->old_symbolTable.push_back(
          LD_INTERN_SymbolTableEntry(symbol_name,
                                     this->index_to_filenames[file_iterator], old_value, size, false, type, "UNKNOWN"));

      vector<uint8_t> section_code;
      this->old_symbolTable.back().getSectionCode().resize(size);
      memcpy(this->old_symbolTable.back().getSectionCode().data(), &this->ALL_code_allMATA[file_iterator][code_offset_in_elf_file], size);
      this->old_symbolTable.back().setOldEntry(entry_number_in_old_symbolTable++);
      this->old_symbolTable.back().setDefined(defined);
      this->old_symbolTable.back().setSectionName(to_string(belonging_section));
    }

    // Razresavanje Tabele Relokacija
    for (const auto &relocation : this->ALL_relocationTableMATA[file_iterator])
    {
      int symbol_index = relocation.target_symbol_index;
      int offset = relocation.offset_within_section;
      int belonging_section = relocation.belonging_section;

      string symbol_name;
      string section_name;

      for (const auto &symbol : this->old_symbolTable)
      {
        //TODO: Umoran sam dodao drugi deo konkjunkcije
        if (symbol.getOldEntry() == symbol_index && symbol.getFileOrigin() == this->index_to_filenames[file_iterator])
        {
          symbol_name = symbol.getName();
        }
        if(belonging_section == symbol.getOldEntry() && symbol.getFileOrigin() == this->index_to_filenames[file_iterator]){
          section_name = symbol.getName();
        }
      }

      this->old_relocationTable.push_back(
          LD_INTERN_RelocTableEntry(symbol_name, section_name, offset, RelocationType::RELOC_ABSOLUTE, 0));
      this->old_relocationTable.back().setFileOrigin(this->index_to_filenames[file_iterator]);
    }
  }
}
void Linker::read_file(const string &fileName)
{
  //cout << "NOVI GAJL" << endl
  //     << endl;
  // Implementation for reading the file and populating the MATA structures
  ifstream file(fileName, ios::binary);
  if (!file.is_open())
  {
    throw runtime_error("Failed to open file: " + fileName);
  }

  uint32_t locationCounter = 0;
  vector<uint8_t> stream_buffer;
  stream_buffer.clear();

  char byte;
  while (file.read(&byte, 1))
  {
    stream_buffer.push_back(static_cast<uint8_t>(byte));
    locationCounter++;
    if (locationCounter == sizeof(MiniHeaderMATA))
    {
      this->ALL_headers.emplace_back();
      memcpy(&this->ALL_headers.back(), stream_buffer.data(), sizeof(MiniHeaderMATA));

      stream_buffer.clear();

      this->ALL_code_allMATA.emplace_back();
      this->ALL_nameTableMATA.emplace_back();
      this->ALL_symbolTableMATA.emplace_back();
      this->ALL_relocationTableMATA.emplace_back();

      this->ALL_code_allMATA.back().resize((this->ALL_headers.back().name_offset - this->ALL_headers.back().code_offset) / sizeof(uint8_t));
      this->ALL_nameTableMATA.back().resize((this->ALL_headers.back().sym_offset - this->ALL_headers.back().name_offset) / sizeof(char));
      this->ALL_symbolTableMATA.back().resize((this->ALL_headers.back().reloc_offset - this->ALL_headers.back().sym_offset) / sizeof(SymbolTableEntryMATA));
      this->ALL_relocationTableMATA.back().resize((this->ALL_headers.back().reloc_end_offset - this->ALL_headers.back().reloc_offset) / sizeof(RelocationTableEntryMATA));
    }
    else if (locationCounter < sizeof(MiniHeaderMATA))
    {
      // Izbegava segmentation fault jer ne proverava neinicijalizovana polja
    }
    else if (locationCounter == this->ALL_headers.back().name_offset)
    {
      if (this->ALL_headers.back().name_offset - this->ALL_headers.back().code_offset > 0)
      {
        memcpy(this->ALL_code_allMATA.back().data(), stream_buffer.data(), stream_buffer.size());
        //cout << "Header: " << endl;
        //cout << "Velicina stream_buffer-a: " << stream_buffer.size() << endl;
        stream_buffer.clear();
        //cout << "Velicina stream_buffer-a: " << stream_buffer.size() << endl;
      }
    }
    else if (locationCounter == this->ALL_headers.back().sym_offset)
    {
      memcpy(this->ALL_nameTableMATA.back().data(), stream_buffer.data(), stream_buffer.size());
      //cout << "Name: " << endl;
      //cout << "Velicina stream_buffer-a: " << stream_buffer.size() << endl;
      stream_buffer.clear();
      //cout << "Velicina stream_buffer-a: " << stream_buffer.size() << endl;
    }
    else if (locationCounter == this->ALL_headers.back().reloc_offset)
    {
      //cout << "Symbol: " << endl;
      //cout << "Lokacija: " << locationCounter << endl;
      //cout << "Broj el. u t. simbola " << this->ALL_symbolTableMATA.back().size() << endl;
      //cout << "Velicina stream_buffer-a: " << stream_buffer.size() << endl;
      for (size_t i = 0; i < stream_buffer.size(); ++i)
      {
        printf("%02X ", stream_buffer[i]);
        if ((i + 1) % 16 == 0)
          std::cout << std::endl;
      }
      //cout << endl;
      //std::cout << std::endl;
      memcpy(this->ALL_symbolTableMATA.back().data(), stream_buffer.data(), stream_buffer.size());
      //cout << "Velicina stream_buffer-a: " << stream_buffer.size() << endl;
      stream_buffer.clear();
      //cout << "Velicina stream_buffer-a: " << stream_buffer.size() << endl;
    }
    else if (locationCounter == this->ALL_headers.back().reloc_end_offset)
    {
      if (this->ALL_headers.back().reloc_end_offset - this->ALL_headers.back().reloc_offset > 0)
      {
        memcpy(this->ALL_relocationTableMATA.back().data(), stream_buffer.data(), stream_buffer.size());
      }
      //cout << "Relocation: " << endl;
      //cout << "Velicina stream_buffer-a: " << stream_buffer.size() << endl;
      stream_buffer.clear();
      //cout << "Velicina stream_buffer-a: " << stream_buffer.size() << endl;
    }
  }

  file.close();
}
void Linker::dump_rawly_read_tables()
{
  for (size_t idx = 0; idx < ALL_code_allMATA.size(); ++idx)
  {
    cout << "=== File/Table Index: " << idx << " ===" << endl;

    cout << "Code Table (ALL_code_allMATA[" << idx << "]):" << endl;
    cout << ALL_code_allMATA[idx].size() << " bytes" << endl;
    for (size_t i = 0; i < ALL_code_allMATA[idx].size(); ++i)
    {
      printf("%02X ", ALL_code_allMATA[idx][i]);
      if ((i + 1) % 16 == 0)
        cout << endl;
    }
    cout << endl
         << endl;

    cout << "Name Table (ALL_nameTableMATA[" << idx << "]):" << endl;
    for (size_t i = 0; i < ALL_nameTableMATA[idx].size(); ++i)
    {
      if (isprint(ALL_nameTableMATA[idx][i]))
        cout << ALL_nameTableMATA[idx][i];
      else
        cout << (unsigned char)ALL_nameTableMATA[idx][i] << dec;
    }
    cout << endl
         << endl;

    cout << "Symbol Table (ALL_symbolTableMATA[" << idx << "]):" << endl;
    for (size_t i = 0; i < ALL_symbolTableMATA[idx].size(); ++i)
    {
      cout << "Entry " << i << ": ";
      cout << "name_offset=" << ALL_symbolTableMATA[idx][i].name_offset << ", ";
      cout << "value=" << ALL_symbolTableMATA[idx][i].value << ", ";
      cout << "size=" << ALL_symbolTableMATA[idx][i].size << ", ";
      cout << "type=" << static_cast<int>(ALL_symbolTableMATA[idx][i].type) << ", ";
      cout << "belonging_section=" << ALL_symbolTableMATA[idx][i].belonging_section << ", ";
      cout << "code_offset_in_elf_file=" << ALL_symbolTableMATA[idx][i].code_offset_in_elf_file << endl;
      cout << "isDefined=" << ALL_symbolTableMATA[idx][i].isDefined << endl;
      cout << "isGlobal=" << ALL_symbolTableMATA[idx][i].isGlobal << endl;
    }
    cout << endl;

    cout << "Relocation Table (ALL_relocationTableMATA[" << idx << "]):" << endl;
    for (size_t i = 0; i < ALL_relocationTableMATA[idx].size(); ++i)
    {
      cout << dec;
      cout << "Entry " << i << ": ";
      cout << "target_symbol_index=" << ALL_relocationTableMATA[idx][i].target_symbol_index << ", ";
      cout << "belonging_section=" << ALL_relocationTableMATA[idx][i].belonging_section << ", ";
      cout << "offset_within_section=" << ALL_relocationTableMATA[idx][i].offset_within_section << endl;
    }
    cout << endl;
  }
}

void Linker::resolve_relocations(){
  for (auto &reloc : relocationTable)
    {
        cout << "SYMBOL NAME: " << reloc.getSymbolName() << endl;
        // Find the symbol in the symbol table
        for (const auto &sym : symbolTable)
        {
            if (sym.getName() == reloc.getSymbolName())
            {
                if (1)
                {
                    // Find the section entry
                    for (auto &section : symbolTable)
                    {
                        if (section.getName() == reloc.getSectionName() && section.getType() == SymbolType::SECTION_TYPE)
                        {
                            cout << "BELONGING SECTION: " << section.getName() << endl;
                            // Update the code at the offset with the symbol's value (assuming little endian)
                            auto &code = section.getSectionCode();
                            uint32_t value = sym.getValue();
                            uint32_t offset = reloc.getOffset();
                            cout << "OFFSET: " << offset << endl;
                            cout << "CODE SIZE: " << code.size() << endl;
                            if (offset + 3 <= code.size())
                            {
                                cout << "ENTERED HERE..." << endl;
                                code[offset] = static_cast<uint8_t>(value & 0xFF);
                                code[offset + 1] = static_cast<uint8_t>((value >> 8) & 0xFF);
                                code[offset + 2] = static_cast<uint8_t>((value >> 16) & 0xFF);
                                code[offset + 3] = static_cast<uint8_t>((value >> 24) & 0xFF);
                            }
                            break;
                        }
                    }
                }
                break;
            }
        }
    }
}

void Linker::read_files(const vector<string> &fileNames)
{
  int32_t index = 0;
  for (const auto &fileName : fileNames)
  {
    read_file(fileName);
    this->index_to_filenames[index++] = fileName;
  }

  this->transfer_MATA_to_OLD_INTERN();
  //this->dump_rawly_read_tables();
  //exit(0);
  this->fix_belonging_section();
  //this->fix_belonging_section_reloc();
  this->printLine_old_symbol_table();
  this->printLine_old_relocation_table();
  this->check_symbols_solveable();
  this->check_multiple_definitions();
  this->make_symbolTable();
  this->make_relocationTable();
  this->resolve_relocations();
  this->printLine_SymbolTable();
  this->printLine_RelocationTable();
}
void Linker::make_mata_executable(string outputFileName){
    this->prepare_code_dump();
    this->prepare_name_table_dump();
    this->prepare_symbol_table_dump();
    this->prepare_relocation_table_dump();

    // Create ELF header
    MiniHeaderMATA header;
    header.code_offset = sizeof(MiniHeaderMATA);
    header.name_offset = header.code_offset + this->code_allMATA_OUT.size() * sizeof(uint8_t);
    header.sym_offset = header.name_offset + this->nameTableMATA_OUT.size() * sizeof(char);
    header.reloc_offset = header.sym_offset + this->symbolTableMATA_OUT.size() * sizeof(SymbolTableEntryMATA);
    header.reloc_end_offset = header.reloc_offset + this->relocationTableMATA_OUT.size() * sizeof(RelocationTableEntryMATA);

    ofstream elfFile(outputFileName, ios::binary);

    if (!elfFile)
    {
        cerr << "Error creating output file." << endl;
        return;
    }

    const uint8_t *header_bytes = reinterpret_cast<const uint8_t *>(&header);
    for (size_t i = 0; i < sizeof(MiniHeaderMATA); ++i)
    {
        elfFile.put(header_bytes[i]);
    }


    // Write code section
    for (const auto &byte : this->code_allMATA_OUT)
    {
        elfFile.put(static_cast<char>(byte));
    }
    for (const char &ch : this->nameTableMATA_OUT)
    {
        elfFile.put(ch);
    }
    for (const auto &entry : this->symbolTableMATA_OUT)
    {
        const uint8_t *entry_bytes = reinterpret_cast<const uint8_t *>(&entry);
        for (size_t i = 0; i < sizeof(SymbolTableEntryMATA); ++i)
        {
            elfFile.put(entry_bytes[i]);
        }
    }
    for (const auto &entry : this->relocationTableMATA_OUT)
    {
        if(this->relocationTableMATA_OUT.size() == 0) break;
        const uint8_t *entry_bytes = reinterpret_cast<const uint8_t *>(&entry);
        for (size_t i = 0; i < sizeof(RelocationTableEntryMATA); ++i)
        {
            elfFile.put(entry_bytes[i]);
        }
    }

    elfFile.close();
}

void Linker::prepare_code_dump(){

      code_allMATA_OUT.clear();
      for (const auto &entry : symbolTable)
      {
        if (entry.getType() == SymbolType::SECTION_TYPE)
        {
          const auto &sectionCode = entry.getSectionCode();
          code_allMATA_OUT.insert(code_allMATA_OUT.end(), sectionCode.begin(), sectionCode.end());
          DIC_sectionCodeOffsets[entry.getName()] = code_size_so_far;
          code_size_so_far += sectionCode.size();
        }
      }
}
void Linker::prepare_name_table_dump()
{
      nameTableMATA_OUT.clear();

      for (const auto &entry : symbolTable)
      {
        for (const char &c : entry.getName())
        {
          nameTableMATA_OUT.push_back(c);
        }
        nameTableMATA_OUT.push_back('\0'); // Null-terminate each string
        DIC_nameTableOffsets[entry.getName()] = name_table_size_so_far;
        name_table_size_so_far += entry.getName().size() + 1; // +1 for null terminator
      }
}
void Linker::prepare_symbol_table_dump()
{
      symbolTableMATA_OUT.clear();
      int index = 0;
      for (const auto &entry : symbolTable)
      {
        int isDefined = entry.isDefined() ? 1 : 0;
        int isGLobal = entry.isGlobal() ? 1 : 0;
        symbolTableMATA_OUT.push_back(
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
      for (auto &entry : symbolTableMATA_OUT)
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
void Linker::prepare_relocation_table_dump(){
      relocationTableMATA_OUT.clear();
      for (const auto &entry : relocationTable)
      {
        relocationTableMATA_OUT.push_back(
            RelocationTableEntryMATA{
                DIC_symbolTableOffsets[entry.getSymbolName()],
                DIC_symbolTableOffsets[entry.getSectionName()],
                static_cast<int32_t>(entry.getOffset())});
      }
      for (const auto &entry : relocationTableMATA_OUT)
      {
        std::cout << "RelocationTableEntryMATA { target_symbol_index: " << entry.target_symbol_index
                  << ", belonging_section: " << entry.belonging_section
                  << ", offset_within_section: " << entry.offset_within_section << " }" << std::endl;
      }
}

void Linker::make_hex_file(const string &outputFileName){
  std::ofstream hexFile(outputFileName+".hex");

  if (!hexFile) {
    std::cerr << "Error creating hex output file." << std::endl;
    return;
  }

  size_t byte_count = 0;
  size_t bytes_to_display = 0;
  hexFile << std::setfill('0') << std::hex;

  bool first_line = true;

  for (const auto &entry : symbolTable) {
    if (entry.getType() != SymbolType::SECTION_TYPE) continue;

    const auto &sectionCode = entry.getSectionCode();

    bytes_to_display = static_cast<uint32_t>(entry.getValue());

    for (size_t i = 0; i < sectionCode.size(); ++i, ++byte_count) {
      if (byte_count % 8 == 0) {
        if (!first_line){
          hexFile << std::endl;
        }
        first_line = false;
        hexFile << std::setw(8) << std::uppercase << (bytes_to_display) << ": ";
        hexFile.flush();
        if (byte_count % 8 != 0) hexFile << std::endl;
      }
      hexFile << std::setw(2) << std::uppercase << static_cast<int>(sectionCode[i]) << " ";
      hexFile.flush();
      bytes_to_display++;
    }
    byte_count = 0;
  }
  
  hexFile.close();
}

int main(int argc, char *argv[])
{
  if (argc < 2)
  {
    cerr << "Usage: " << argv[0] << " [-o <output_file_name>] [-place=<section_name>@<address>] [-hex] <input_file1> [input_file2 ...]" << endl;
    return 1;
  }

  string output_file = "a.out";
  vector<pair<string, uint32_t>> section_placements;
  bool hex_output = false;
  vector<string> input_files;

  for (int i = 1; i < argc; ++i)
  {
    string arg = argv[i];
    if (arg == "-o")
    {
      if (i + 1 < argc)
      {
        output_file = argv[++i];
      }
      else
      {
        cerr << "Error: -o requires an argument." << endl;
        return 1;
      }
    }
    else if (arg.rfind("-place=", 0) == 0)
    {
      // Format: -place=<section_name>@<address>
      string place_arg = arg.substr(7);
      size_t at_pos = place_arg.find('@');
      if (at_pos == string::npos || at_pos == 0 || at_pos == place_arg.size() - 1)
      {
        cerr << "Error: Invalid -place argument format." << endl;
        return 1;
      }
      string section_name = place_arg.substr(0, at_pos);
      string address_str = place_arg.substr(at_pos + 1);
      uint32_t address = 0;
      try
      {
        address = stoul(address_str, nullptr, 0);
      }
      catch (...)
      {
        cerr << "Error: Invalid address in -place argument." << endl;
        return 1;
      }
      section_placements.emplace_back(section_name, address);
    }
    else if (arg == "-hex")
    {
      hex_output = true;
    }
    else if (!arg.empty() && arg[0] == '-')
    {
      cerr << "Unknown option: " << arg << endl;
      return 1;
    }
    else
    {
      input_files.push_back(arg);
    }
  }

  if (input_files.empty())
  {
    cerr << "Error: No input files specified." << endl;
    return 1;
  }

  try
  {
    auto ld = make_unique<Linker>();
    //order section placements
    ld->set_section_placements(section_placements);
    ld->read_files(input_files);
    ld->make_mata_executable(output_file);
    if(hex_output) ld->make_hex_file(output_file);
  }
  catch (const exception &e)
  {
    cerr << "Error: " << e.what() << endl;
    return 1;
  }

  return 0;
}

void Linker::printLine_old_symbol_table()
{
  // Print header
  std::cout << std::left
            << std::setw(20) << "Name"
            << std::setw(15) << "File Origin"
            << std::setw(10) << "Value"
            << std::setw(8)  << "Size"
            << std::setw(8)  << "Defined"
            << std::setw(6)  << "Type"
            << std::setw(15) << "Section Name"
            << std::setw(10) << "OldIdx"
            << std::setw(8)  << "Global"
            << std::endl;

  std::cout << std::string(100, '-') << std::endl;

  for (const auto &entry : old_symbolTable)
  {
    std::cout << std::left
              << std::setw(20) << entry.getName()
              << std::setw(15) << entry.getFileOrigin()
              << std::setw(10) << entry.getValue()
              << std::setw(8)  << entry.getSize()
              << std::setw(8)  << (entry.isDefined() ? "true" : "false")
              << std::setw(6)  << static_cast<int>(entry.getType())
              << std::setw(15) << entry.getSectionName()
              << std::setw(10) << entry.getOldEntry()
              << std::setw(8)  << (entry.isGlobal() ? "true" : "false")
              << std::endl;
  }
}
void Linker::printLine_old_relocation_table()
{
  cout << endl << endl;
  // Print header
  std::cout << std::left
            << std::setw(20) << "File Origin"
            << std::setw(20) << "Symbol Name"
            << std::setw(15) << "Section Name"
            << std::setw(10) << "Offset"
            << std::setw(10) << "Type"
            << std::endl;

  std::cout << std::string(60, '-') << std::endl;

  for (const auto &entry : old_relocationTable)
  {
    std::cout << std::left
              << std::setw(20) << entry.getFileOrigin()
              << std::setw(20) << entry.getSymbolName()
              << std::setw(15) << entry.getSectionName()
              << std::setw(10) << entry.getOffset()
              << std::setw(10) << static_cast<int>(entry.getType())
              << std::endl;
  }
  cout << endl;
}
void Linker::printLine_SymbolTable()
{
  cout << endl;
  cout << "=== Symbol Table ===" << endl;
  // Print header
  std::cout << std::left
            << std::setw(20) << "Name"
            << std::setw(10) << "Value"
            << std::setw(8)  << "Size"
            << std::setw(8)  << "Defined"
            << std::setw(6)  << "Type"
            << std::setw(15) << "Section Name"
            << std::setw(10) << "OldIdx"
            << std::setw(8)  << "Global"
            << std::endl;

  std::cout << std::string(100, '-') << std::endl;

  for (const auto &entry : this->symbolTable)
  {
    std::cout << std::left
              << std::setw(20) << entry.getName()
              << std::setw(10) << std::hex << entry.getValue() << std::dec
              << std::setw(8)  << entry.getSize()
              << std::setw(8)  << (entry.isDefined() ? "true" : "false")
              << std::setw(6)  << static_cast<int>(entry.getType())
              << std::setw(15) << entry.getSectionName()
              << std::setw(10) << entry.getOldEntry()
              << std::setw(8)  << (entry.isGlobal() ? "true" : "false")
              << std::endl;
    }
    cout << endl;
}
void Linker::printLine_RelocationTable(){
  cout << "=== Relocation Table ===" << endl;
  // Print header
  std::cout << std::left
            << std::setw(20) << "Symbol Name"
            << std::setw(15) << "Section Name"
            << std::setw(10) << "Offset"
            << std::setw(10) << "Type"
            << std::endl;

  std::cout << std::string(60, '-') << std::endl;

  for (const auto &entry : this->relocationTable)
  {
    std::cout << std::left
              << std::setw(20) << entry.getSymbolName()
              << std::setw(15) << entry.getSectionName()
              << std::setw(10) << std::hex << entry.getOffset() << std::dec
              << std::setw(10) << static_cast<int>(entry.getType())
              << std::endl;
  }
  cout << endl;
}