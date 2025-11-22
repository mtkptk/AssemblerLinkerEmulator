#include "./ASS_INTERN_SymbolTableEntry.hpp"

struct MiniHeaderMATA
{
  char magic[4] = {'M', 'A', 'T', 'A'}; //ELF mockery

  int code_offset;  //Offset do pocetka samog koda sekcija
  int name_offset;  //Offset do tabele imeena simbola
  int sym_offset;   //Offset do tabele simbola
  int reloc_offset; //Offset do tabele relokacija
  int reloc_end_offset; //Offset do kraja tabele relokacija
};

struct SymbolTableEntryMATA
{
  int name_offset; // Offset unutar tabele imena
  int value;       // Vrednost simbola (npr. adresa)
  uint32_t size;   // Velicina simbola (korisno za sekcije i otpakivanje njihovog koda)
  SymbolType type;       // Tip simbola (npr. LABEL, SECTION)
  int belonging_section; // Indeks sekcije kojoj simbol pripada
  int code_offset_in_elf_file; //Offset pocetka koda ovog simbola (nakon code_offset iz headera)
  int isGlobal; // 0 - lokalni, 1 - globalni
  int isDefined;
};

struct RelocationTableEntryMATA
{
  int target_symbol_index;  //Index simbola u tabeli simbola (njega relociramo)
  int belonging_section;    // Indeks sekcije kojoj relokacija pripada
  int offset_within_section; // Offset unutar sekcije gde se relokacija dešava
};