#pragma once

#include <cstdint>
#include <vector>
#include <map>
#include <string>

// Ulaz emulatora je -hex datoteka (njome cemo inicijalizovati memoriju)
// Emulacija je jedino moguca ako korektno mozemo ucitati adrese
// Nailaskom na HALT emulacija se zaustavlja. Potom se printa stanje svih 16 registara.

class Emulator {
  private:

  const uint32_t program_start = 0x40000000;
  const uint32_t memory_masked_registers_begin = 0xFFFFFF00;
  const uint32_t stack_begin = 0x0;
  const uint32_t handle_begin = 0x0;

  //STATUS registar

  const int32_t STATUS_TIMER_SET = 1 << 0;
  const int32_t STATUS_TERMINAL_SET = 1 << 1;
  const int32_t STATUS_MASK_INTERRUPT = 1 << 2; //Maskiranje spoljasnjih prekida

  //GPR

  int32_t registers[16] = {0}; // 16 general purpose registers
  int32_t PSW = 0;
  int32_t CSR[3] = {0};

  //Prekidi: Imamo samo jednu prekidnu rutinu, njen pocetak je definisan vrednoscu HANDLE registra.
  // Uzrok ulaska u prekidnu rutinu nalazi se u CAUSE registru. uzrok iz {1, 2, 3, 4}
  // Svaka masinska procesorska instrukcija se izvrsava atomicno. Potom proveravamo zahtev za prekid.
  //  Ulazak u prekidnu rutinu: PUSH PSW, PUSH RA, MASK_INTERRUPTS.

  enum CAUSE_VALUES{
    BAD_INSTRUCTION = 1, TIMER_INTERRUPT = 2, TERMINAL_INTERRUPT = 3, SOFTWARE_INTERRUPT = 4
  };

  std::map<uint32_t, uint8_t> memory;

  void print_registers() const;
  void print_memory() const;
  uint8_t help_parse_hex(uint8_t hex_byte);

  uint8_t regA(uint32_t instruction) const;
  uint8_t regB(uint32_t instruction) const;
  uint8_t regC(uint32_t instruction) const;
  int32_t disp(uint32_t instruction) const;
  uint8_t opcode(uint32_t instruction) const;
  uint8_t modifier(uint32_t instruction) const;

  void store_4B_to_memory(uint32_t address, uint32_t value);
  void store_4B_to_memory_little_endian(uint32_t address, uint32_t value);
  uint32_t load_4B_from_memory(uint32_t address) const;
  uint32_t load_4B_from_memory_little_endian(uint32_t address) const;


public:
  void read_file(std::string path);
  void emulate();
};