#include <fstream>
#include <iostream>
#include <memory>
#include <iomanip>
#include "../inc/emulator.hpp"

using namespace std;

uint8_t Emulator::help_parse_hex(uint8_t byte)
{
  if (byte >= '0' && byte <= '9')
  {
    return byte - '0';
  }
  else if (byte >= 'A' && byte <= 'F')
  {
    return byte - 'A' + 10;
  }
  else if (byte >= 'a' && byte <= 'f')
  {
    return byte - 'a' + 10;
  }
  throw std::invalid_argument("Invalid hex byte");
}
uint8_t Emulator::regA(uint32_t instruction) const
{
  return (((instruction << 8) >> 28) & 0x0F);
}
uint8_t Emulator::regB(uint32_t instruction) const
{
  return (((instruction << 12) >> 28) & 0x0F);
}
uint8_t Emulator::regC(uint32_t instruction) const
{
  return (((instruction << 16) >> 28) & 0x0F);
}
int32_t Emulator::disp(uint32_t instruction) const
{
  int32_t value = instruction & 0x00000FFF;
  if (value & 0x800) { // Check sign bit (bit 11)
    value |= 0xFFFFF000; // Sign-extend to 32 bits
  }
  return value;
}
uint8_t Emulator::modifier(uint32_t instruction) const
{
  return ((instruction << 4) >> 28) & 0x0F;
}
uint8_t Emulator::opcode(uint32_t instruction) const
{
  return (instruction >> 28) & 0x0F;
}

void Emulator::emulate()
{

  registers[15] = this->program_start;
  registers[14] = this->stack_begin;
  CSR[1] = this->handle_begin;

  uint32_t instruction = 0;

  uint32_t hex_line_counter = 1;
  do
  {
    instruction = (this->memory[registers[15]] << 24) |
                  (this->memory[registers[15] + 1] << 16) |
                  (this->memory[registers[15] + 2] << 8) |
                  (this->memory[registers[15] + 3] << 0);
    registers[15] += 4; //Increment PC

    //this->print_registers();
    //cout << "Continuing..." << endl;

    if (instruction >> 28 == 0x00)
    {
      // HALT instruction
      this->print_registers();
      break;
    }
    else if (instruction >> 28 == 0x01)
    {
      if (disp(instruction) == 0x01)
      {
        // IRET instruction
        registers[15] = load_4B_from_memory(registers[14]); // Pop PC
        registers[14] += 4;
        CSR[0] = load_4B_from_memory(registers[14]); // Pop Status
        registers[14] += 4;
        CSR[2] = 0x0; // Reset Cause
      } else {
        // SOFTWARE Interrupt
        registers[14] -= 4;
        store_4B_to_memory(registers[14], CSR[0]); // Push Status
        registers[14] -= 4;
        store_4B_to_memory(registers[14], registers[15]); // Push PC
        CSR[2] = CAUSE_VALUES::SOFTWARE_INTERRUPT;
        CSR[0] = 0x0;           // Set Status to 1
        registers[15] = CSR[1]; // pc <- handle
      }
    }
    else if (instruction >> 28 == 0x02)
    {
      // CALL instruction, uvek je velicine 2B
      registers[15] += 4;
      registers[14] -= 4;
      store_4B_to_memory(registers[14], registers[15]); // Push PC
      
      //Nezavisno od modifikatora, jedno mesto iznad tekuceg pc se nalazi se bilo IMM bilo SYM gde skaces.
      //TODO postoje sanse da sam bio nedosledan sa endianess.
      registers[15] = load_4B_from_memory_little_endian(registers[regA(instruction)] + registers[regB(instruction)] + disp(instruction));
    }
    else if (instruction == 0x93FE0FFC)
    {
      // RET instruction
      registers[15] = load_4B_from_memory(registers[14]); // Pop PC
      registers[14] += 4;
    }
    else if (instruction >> 28 == 0x03)
    {
      registers[15] += 4; // Increment PC
      
      //JMP
      if(instruction ==0x30F00FFC){
        registers[15] = load_4B_from_memory_little_endian(regA(instruction) + regB(instruction) + disp(instruction));
      }
      //BEQ
      else if(modifier(instruction) == 0x01){
        if( registers[regB(instruction)] == registers[regC(instruction)]){
          registers[15] = registers[regA(instruction)]+disp(instruction);
        }
      }
      // BNE
      else if(modifier(instruction) == 0x02){
        if( registers[regB(instruction)] != registers[regC(instruction)]){
          registers[15] = registers[regA(instruction)]+disp(instruction);
        }
      }
      // BGT
      else if(modifier(instruction) == 0x03){
        if( static_cast<int32_t>(registers[regB(instruction)]) > static_cast<int32_t>(registers[regC(instruction)])){
          registers[15] = registers[regA(instruction)]+disp(instruction);
        }
      }
      else if(modifier(instruction) == 0x08){
        registers[15] = this->load_4B_from_memory_little_endian(registers[regA(instruction)]+disp(instruction));
      }
      else if(modifier(instruction) == 0x09){
        if( registers[regB(instruction)] == registers[regC(instruction)]){
          registers[15] = this->load_4B_from_memory_little_endian(registers[regA(instruction)]+disp(instruction));
        }
      } else if (modifier(instruction) == 0x0a){
        if( registers[regB(instruction)] != registers[regC(instruction)]){
          registers[15] = this->load_4B_from_memory_little_endian(registers[regA(instruction)]+disp(instruction));
        }
      } else if(modifier(instruction) == 0x0b){
        if( static_cast<int32_t>(registers[regB(instruction)]) > static_cast<int32_t>(registers[regC(instruction)])){
          registers[15] = this->load_4B_from_memory_little_endian(registers[regA(instruction)] + disp(instruction));
        }
      }
    }
    //TODO PUSH, POP iz grupa 8 i 9, respektivno
    //XCHG
    else if (instruction >> 28 == 0x04){
      uint32_t a = 0;
      a = registers[regB(instruction)];
      registers[regB(instruction)] = registers[regC(instruction)];
      registers[regC(instruction)] = a;
    }
    //ADD, SUB, MUL, DIV
    else if (instruction >> 28 == 0x05){
      if(modifier(instruction) == 0x00){
        // ADD
        registers[regA(instruction)] = registers[regC(instruction)] + registers[regB(instruction)];
      }
      else if(modifier(instruction) == 0x01){
        // SUB
        registers[regA(instruction)] = registers[regC(instruction)] - registers[regB(instruction)];
      }
      else if(modifier(instruction) == 0x02){
        // MUL
        registers[regA(instruction)] = registers[regC(instruction)] * registers[regB(instruction)];
      }
      else if(modifier(instruction) == 0x03){
        //DIV
        if (registers[regB(instruction)] == 0)
        {
          cerr << "Error: Division by zero in instruction: " << std::hex << instruction << std::dec << endl;
        }
          // Handle division by zero, could throw an exception or set an error status
        registers[regA(instruction)] = registers[regC(instruction)] / registers[regB(instruction)];
      }
    } else if (instruction >> 28 == 0x06){
      // NOT
      if(modifier(instruction) == 0x00){
        registers[regA(instruction)] = ~registers[regB(instruction)];
      }
      //AND
      else if(modifier(instruction) == 0x01){
        registers[regA(instruction)] = registers[regB(instruction)] & registers[regC(instruction)];
      }
      //OR
      else if(modifier(instruction) == 0x02){
        registers[regA(instruction)] = registers[regB(instruction)] | registers[regC(instruction)];
      }
      //XOR
      else if(modifier(instruction) == 0x03){
        registers[regA(instruction)] = registers[regB(instruction)] ^ registers[regC(instruction)];
      }
    } else if( instruction >> 28 == 0x07){
      //SHL, SHR
      if(modifier(instruction) == 0x00){
        // SHL
        registers[regA(instruction)] = registers[regC(instruction)] << registers[regB(instruction)];
      }
      else if(modifier(instruction) == 0x01){
        // SHR
        registers[regA(instruction)] = registers[regC(instruction)] >> registers[regB(instruction)];
      }
    }
    else if (instruction >> 28 == 0x08){
      registers[15] += 4;
      if(modifier(instruction) == 0x00){
        this->store_4B_to_memory_little_endian(registers[regA(instruction)] + registers[regB(instruction)] + disp(instruction), registers[regC(instruction)]);
        //this->print_memory();
        //cout << "Value " << hex << this->memory[registers[regA(instruction)]] << " @ Memory location " << hex <<registers[regA(instruction)] + registers[regB(instruction)] + disp(instruction)<<endl;
      }
      else if(modifier(instruction) == 0x02){
        this->store_4B_to_memory_little_endian(this->load_4B_from_memory_little_endian(registers[regA(instruction)] + registers[regB(instruction)] + disp(instruction)), registers[regC(instruction)]);
        this->print_memory();
      }
      else if(modifier(instruction) == 0x01){
        registers[regA(instruction)] = registers[regA(instruction)] + disp(instruction);
        this->store_4B_to_memory_little_endian(registers[regA(instruction)], registers[regC(instruction)]);
      }
    } else if(instruction >> 28 == 0x09){
      if(modifier(instruction) == 0x00){
        //CSR READ
        registers[regA(instruction)] = CSR[regB(instruction)];
      }
      else if(modifier(instruction) == 0x04){
        //CSR WRITE
        CSR[regB(instruction)] = registers[regA(instruction)];
      }
      else if(modifier(instruction) == 0x03){
        //POP
        registers[regA(instruction)] = load_4B_from_memory_little_endian(registers[regB(instruction)]); // Pop value from stack
        registers[regB(instruction)] += disp(instruction); // Increment stack pointer
      } else if(modifier(instruction) == 0x09){
        registers[15] += 4;
        uint32_t mem_adresa = load_4B_from_memory_little_endian(registers[regB(instruction)] + registers[regC(instruction)] + disp(instruction));
        registers[regA(instruction)] = load_4B_from_memory_little_endian(mem_adresa);

      } else if(modifier(instruction) == 0x01){
        registers[15] += 4;
        registers[regA(instruction)] = registers[regB(instruction)] + disp(instruction);
      } else if(modifier(instruction) == 0x02){
        registers[15] += 4;
        uint32_t mem_adresa = load_4B_from_memory_little_endian(registers[regB(instruction)] + registers[regC(instruction)] + disp(instruction));
        registers[regA(instruction)] = mem_adresa;
      } else if(modifier(instruction) == 0x06){
        registers[15] += 4;
        CSR[regA(instruction)] = load_4B_from_memory_little_endian(registers[regB(instruction)] + registers[regC(instruction)] + disp(instruction));
      }
    }

    cout << "PC @: " << hex << registers[15] << dec << endl;
  } while (1);
}

void Emulator::print_registers() const
{
  int i = 0;
  for (const auto &reg : this->registers)
  {
    std::cout << "Reg: " << i++
              << " = 0x" << std::hex << std::setw(8) << std::setfill('0') << static_cast<uint32_t>(reg)
              << std::dec << std::endl;
  }
}

void Emulator::read_file(std::string path)
{
  // Use a map to allow arbitrary starting addresses
  std::ifstream file(path, std::ios::binary);
  if (!file)
  {
    throw std::runtime_error("Failed to open file: " + path);
  }

  memory.clear(); // assuming memory is std::map<uint32_t, uint8_t>

  while (file)
  {
    uint8_t read_index_bytes[8];
    file.read(reinterpret_cast<char *>(read_index_bytes), sizeof(read_index_bytes));
    uint32_t address = 0;

    for (int i = 0; i < 8; ++i)
    {
      if (i % 2 == 0)
      {
        address = (address << 8) | ((help_parse_hex(read_index_bytes[i]) << 4) | help_parse_hex(read_index_bytes[i + 1]));
      }
    }

    // Skips ': '
    file.seekg(2, std::ios::cur);


    for (int i = 0; i < 8; ++i)
    {
      uint8_t value_read[2];
      uint8_t value;
      file.read(reinterpret_cast<char *>(value_read), sizeof(value_read));
      //TODO: Kada bude vise sekcija koje se zavrsavaju na 4B treba procitati /r tj /n 
      if(file.eof()){
        file.close();
        break;
      } else if(value_read[0] == '\n' || value_read[0] == '\r'){
        file.seekg(-2, std::ios::cur);
        break;
      }
      value = (help_parse_hex(value_read[0]) << 4) | help_parse_hex(value_read[1]);
      memory[address++] = value;
      file.seekg(1, std::ios::cur);
    }

    if(file.eof()) break;

    uint8_t end_byte;
    file.read(reinterpret_cast<char *>(&end_byte), sizeof(end_byte));
    
    if(file.eof()){
      file.close();
      break;
    }

    /*cout << "END BYTE: " << end_byte;
    // Ne znam zasto ovo radi... kosa crta i EOF ali ok...
    if (end_byte != '\n' && end_byte != '\r' && end_byte != EOF && end_byte != '/' && end_byte != ' ')
    {
      cout << "Bad byte: " << end_byte;
      throw std::runtime_error("Invalid end byte in file: " + path);
    }
    if (end_byte == EOF)
      break;
    }
    */
  }
  //this->print_memory();
}
void Emulator::print_memory() const
{
  for (const auto &pair : memory)
  {
    std::cout << "Address: " << std::hex << pair.first
              << " Value: " << std::hex << static_cast<int>(pair.second)
              << std::dec << std::endl;
  }
}

int main(int argc, char *argv[])
{

  if (argc != 2)
  {
    std::cerr << "Usage: " << argv[0] << " <file_name>" << std::endl;
    return 1;
  }
  auto emu = make_unique<Emulator>();
  emu->read_file(argv[1]);
  emu->emulate();
  return 0;
}

void Emulator::store_4B_to_memory(uint32_t address, uint32_t value){
  memory[address] = (value >> 24) & 0xFF;
  memory[address + 1] = (value >> 16) & 0xFF;
  memory[address + 2] = (value >> 8) & 0xFF;
  memory[address + 3] = value & 0xFF;
}

void Emulator::store_4B_to_memory_little_endian(uint32_t address, uint32_t value){
  memory[address] = value & 0xFF;
  memory[address + 1] = (value >> 8) & 0xFF;
  memory[address + 2] = (value >> 16) & 0xFF;
  memory[address + 3] = (value >> 24) & 0xFF;
}

uint32_t Emulator::load_4B_from_memory(uint32_t address) const {
  return (memory.at(address) << 24) |
         (memory.at(address + 1) << 16) |
         (memory.at(address + 2) << 8) |
         (memory.at(address + 3));
}

uint32_t Emulator::load_4B_from_memory_little_endian(uint32_t address) const {
  return (memory.at(address)) |
         (memory.at(address + 1) << 8) |
         (memory.at(address + 2) << 16) |
         (memory.at(address + 3) << 24);
}