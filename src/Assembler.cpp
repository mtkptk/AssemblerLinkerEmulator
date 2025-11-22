#include <string>
#include <iostream>
#include <iomanip>
#include <vector>
#include <fstream>
#include "../inc/Assembler.hpp"

using namespace std;

void Assembler::symbolTableWriteLine() const
{
    cout << left << setw(15) << "Name"
         << setw(10) << "Value"
         << setw(10) << "Size"
         << setw(10) << "Global"
         << setw(15) << "Type"
         << setw(15) << "Section"
         << setw(10) << "isDefined" << endl;
    cout << string(85, '-') << endl;

    for (const auto &entry : symbolTable)
    {
        cout << left << setw(15) << entry.getName()
             << setw(10) << entry.getValue()
             << setw(10) << entry.getSize()
             << setw(10) << (entry.isGlobal() ? "Yes" : "No")
             << setw(15) << entry.getType()
             << setw(15) << entry.getSectionName()
             << setw(10) << (entry.isDefined() ? "Yes" : "No")
             << endl;
    }
}
void Assembler::relocationTableWriteLine() const
{
    cout << left << setw(20) << "Symbol Name"
         << setw(20) << "Section Name"
         << setw(10) << "Offset"
         << setw(15) << "Type"
         << setw(10) << "Addend" << endl;
    cout << string(75, '-') << endl;

    for (const auto &entry : relocationTable)
    {
        cout << left << setw(20) << entry.getSymbolName()
             << setw(20) << entry.getSectionName()
             << setw(10) << entry.getOffset()
             << setw(15) << entry.getType()
             << setw(10) << entry.getAddend()
             << endl;
    }
}
void Assembler::codeWriteLine() const
{
    for (const auto &entry : symbolTable)
    {
        if (entry.getType() == SymbolType::SECTION_TYPE)
        {
            cout << "Section: " << entry.getName() << endl;
            const vector<uint8_t> &code = entry.getSectionCode();
            for (size_t i = 0; i < code.size(); ++i)
            {
                cout << hex << setw(2) << (static_cast<uint32_t>(code[i]) & 0xFF) << " ";
                if ((i + 1) % 4 == 0)
                {
                    cout << "\t";
                }
                if ((i + 1) % 8 == 0)
                {
                    cout << endl;
                }
            }
            cout << endl;
        }
    }
}

void Assembler::GLOBAL_DIRECTIVE()
{
    // Check if symbolName is already in symbolTable
    // If it exists, update its global status
    // If it doesn't exist, create a new ASS_INTERN_SymbolTableEntry and add it to

    // VAZNA POSLEDICA (ili pretpostavka): Naziv simbola je jedinstven u okviru celog programa
    //  (ne samo u okviru sekcije)

    for (const auto &symbolName : this->parsedSymbols)
    {
        bool exists = false;
        ASS_INTERN_SymbolTableEntry *existing_entry = nullptr;

        for (auto &entry : symbolTable)
        {
            if (entry.getName() == symbolName)
            {
                exists = true;
                existing_entry = &entry;
                break;
            }
        }
        if (!exists)
        {
            symbolTable.push_back(ASS_INTERN_SymbolTableEntry(
                /*name=*/symbolName,
                /*value=*/0,
                /*size=*/symbolName.length(),
                /*global=*/true,
                /*type=*/SymbolType::UNKNOWN_TYPE,
                /*section=*/"UNKNOWN"));
        }
        else
        {
            existing_entry->setGlobal(true);
        }
    }
}
void Assembler::EXTERN_DIRECTIVE()
{
    // Check if symbolName is already in symbolTable
    // If it exists, update its global status
    // If it doesn't exist, create a new ASS_INTERN_SymbolTableEntry and add it to

    cout << "Processing EXTERN directive for symbols: " << endl;
    for (const auto &symbolName : this->parsedSymbols)
    {
        bool exists = false;
        ASS_INTERN_SymbolTableEntry *existing_entry = nullptr;

        for (auto &entry : symbolTable)
        {
            if (entry.getName() == symbolName)
            {
                exists = true;
                existing_entry = &entry;
                break;
            }
        }
        if (!exists)
        {
            symbolTable.push_back(ASS_INTERN_SymbolTableEntry(
                /*name=*/symbolName,
                /*value=*/0,
                /*size=*/symbolName.length(),
                /*global=*/true,
                /*type=*/SymbolType::UNKNOWN_TYPE,
                /*section=*/"EXTERN"));
        }
        else
        {
            existing_entry->setGlobal(true);
            existing_entry->setSectionName("EXTERN");
        }
    }
}
void Assembler::SECTION_DIRECTIVE(const string &sectionName)
{
    /// 1. Zatvori tekucu sekciju (ako je uopste otvorena). Apdejtuj njenu velicinu u tabeli simobla.
    /// 2. Da li je ime za novu sekciju vec zauzeto?
    /// 3. Ako nije, pitaj se da li takva sekcija vec postoji. Onda je samo "nastavi"
    /// 4. Ako nije, i sekcija ne postoji, dodaj novu sekciju u tabelu simbola.

    // Either way close the current section:
    if (this->currentSection != "UNKNOWN")
    {
        // Update the size of the current section in the symbol table
        for (auto &entry : symbolTable)
        {
            if (entry.getName() == this->currentSection && entry.getType() == SymbolType::SECTION_TYPE)
            {
                entry.setSize(this->locationCounter);
                break;
            }
        }
    }

    // Check if name is already taken, note that it is allowed to continue with one section after closing it
    bool name_taken = false;
    bool section_already_exists = false;
    ASS_INTERN_SymbolTableEntry *existing_section = nullptr;
    for (auto &entry : symbolTable)
    {
        if (entry.getName() == sectionName && entry.getType() != SymbolType::SECTION_TYPE)
        {
            name_taken = true;
        }
        if (entry.getName() == sectionName && entry.getType() == SymbolType::SECTION_TYPE)
        {
            section_already_exists = true;
            existing_section = &entry;
        }
    }

    if (name_taken)
    {
        cerr << "Error: Symbol with name '" << sectionName << "' already exists in the symbol table." << endl;
        return;
    }
    else if (section_already_exists)
    {
        // Section already exists, can continue with it
        this->currentSection = sectionName;
        this->locationCounter = existing_section->getSize();
    }
    else
    {
        // Add new section to symbolTable
        symbolTable.push_back(ASS_INTERN_SymbolTableEntry(
            /*name=*/sectionName,
            /*value=*/0,
            /*size=*/0,
            /*global=*/false,
            /*type=*/SymbolType::SECTION_TYPE,
            /*section=*/sectionName));
        this->currentSection = sectionName;
        this->locationCounter = 0;
    }
}
void Assembler::WORD_DIRECTIVE()
{
    if (this->currentSection == "UNKNOWN")
    {
        cerr << "Error: Cannot write WORD directive outside of a section." << endl;
        return;
    }

    // Write literal values as words (little endian)
    for (const auto literal : this->parsedLiterals)
    {
        for (uint32_t byte : ASS_INTERN_SymbolTableEntry::rewrite_in_little_endian(static_cast<uint32_t>(literal)))
        {
            this->writeByte(static_cast<uint8_t>(byte));
        }
    }

    // Write symbol references as words (with relocation if needed)
    for (const auto &symbolName : this->parsedSymbols)
    {
        bool found = false;
        for (auto &entry : symbolTable)
        {
            if (entry.getName() == symbolName)
            {
                found = true;
                if (0) // entry.isDefined())
                {
                    // Symbol is defined, write its value
                    for (uint32_t byte : ASS_INTERN_SymbolTableEntry::rewrite_in_little_endian(static_cast<uint32_t>(entry.getValue())))
                    {
                        this->writeByte(static_cast<uint8_t>(byte));
                    }
                }
                else
                {
                    // Symbol is not defined, add relocation and write placeholder
                    this->relocationTable.push_back(ASS_INTERN_RelocTableEntry(
                        symbolName,
                        this->currentSection,
                        this->locationCounter,
                        RelocationType::RELOC_SYMBOL_REL));
                    this->writeWord(0);
                }
                break;
            }
        }
        if (!found)
        {
            // Symbol not in table, add as undefined, add relocation, write placeholder
            this->relocationTable.push_back(ASS_INTERN_RelocTableEntry(
                symbolName,
                this->currentSection,
                this->locationCounter,
                RelocationType::RELOC_SYMBOL_REL));
            this->writeWord(0);
            this->symbolTable.push_back(ASS_INTERN_SymbolTableEntry(
                /*name=*/symbolName,
                /*value=*/0,
                /*size=*/0,
                /*global=*/false,
                /*type=*/SymbolType::UNKNOWN_TYPE,
                /*section=*/this->currentSection));
        }
    }
}
void Assembler::SKIP_DIRECTIVE(const uint32_t literalValue)
{
    if (this->currentSection == "UNKNOWN")
    {
        cerr << "Error: Cannot SKIP outside of a section." << endl;
        return;
    }
    for (int i = 0; i < literalValue; i++)
    {
        this->writeByte(0); // Write zero bytes to skip
    }
}
void Assembler::END_DIRECTIVE()
{
    // Close the current section and update its size
    if (this->currentSection != "UNKNOWN")
    {
        for (auto &entry : symbolTable)
        {
            if (entry.getName() == this->currentSection && entry.getType() == SymbolType::SECTION_TYPE)
            {
                entry.setSize(this->locationCounter);
                break;
            }
        }
        this->currentSection = "UNKNOWN"; // Reset current section
        this->locationCounter = 0;        // Reset location counter
    }
    else
    {
        cerr << "Error: No section is currently open." << endl;
    }
    this->patch_relocations(); // Patch relocations after END directive
}

void Assembler::ADD_LABEL(const string &labelName)
{
    // Check if the label already exists in the symbol table
    for (auto &entry : symbolTable)
    {
        if (entry.getName() == labelName && entry.getType() != SymbolType::SECTION_TYPE && !entry.isDefined())
        {
            entry.setValue(this->locationCounter);
            entry.setDefined(true);
            if(entry.getSectionName() == "UNKNOWN") entry.setSectionName(this->currentSection);
            return;
        }
    }

    // If it doesn't exist, create a new label entry
    symbolTable.push_back(ASS_INTERN_SymbolTableEntry(
        /*name=*/labelName,
        /*value=*/this->locationCounter,
        /*size=*/0,
        /*global=*/false,
        /*type=*/SymbolType::LABEL_TYPE,
        /*section=*/this->currentSection,
        /*isDefined=*/true));
}

void Assembler::HALT_INSTRUCTION()
{
    if (this->currentSection == "UNKNOWN")
    {
        cerr << "Error: Cannot write HALT instruction outside of a section." << endl;
        return;
    }

    this->writeWord(0x00000000);
}
void Assembler::INT_INSTRUCTION()
{
    if (this->currentSection == "UNKNOWN")
    {
        cerr << "Error: Cannot write INT instruction outside of a section." << endl;
        return;
    }

    this->writeWord(0x10000000);
}
void Assembler::IRET_INSTRUCTION()
{
    if (this->currentSection == "UNKNOWN")
    {
        cerr << "Error: Cannot write IRET instruction outside of a section." << endl;
        return;
    }
    // Nazalost, ubicu se ako ne uhvatim ovu krivinu, dosl ubiti.
    this->writeWord(0x10000001);
}
void Assembler::CALL_LITERAL_INSTRUCTION(uint32_t literalValue)
{
    if (this->currentSection == "UNKNOWN")
    {
        cerr << "Error: Cannot write CALL instruction outside of a section." << endl;
        return;
    }
    // CALL instruction code
    this->writeWord(0x20F00FFC); // pc <- PC(koji je na +8B) + displacement (koji je -4B)
    // CALL instruction operand (literal value)
    for (uint32_t byte : ASS_INTERN_SymbolTableEntry::rewrite_in_little_endian(literalValue))
    {
        this->writeByte(static_cast<uint8_t>(byte));
    }
    // TODO: Mangle with PC (pokazuje na sledecu instrukciju (dakle +4B, kako je sledeca instrukcija na +8B, treba to da emuliramo))
}
void Assembler::CALL_SYMBOL_INSTRUCTION(const string &symbolName)
{
    if (this->currentSection == "UNKNOWN")
    {
        cerr << "Error: Cannot write CALL instruction outside of a section." << endl;
        return;
    }
    this->writeWord(0x21F00FFC);
    // Find the symbol in the symbol table
    for (const auto &sym : symbolTable)
    {
        if (sym.getName() == symbolName)
        {
            if (0) // sym.isDefined())
            {
                /*
                for (uint32_t byte : ASS_INTERN_SymbolTableEntry::rewrite_in_little_endian(sym.getValue()))
                {
                    this->writeByte(static_cast<uint8_t>(byte));
                }
                return;
                TODO: Ovde stvarno treba PC-relativna relokacija, al da se ne bih cimao, radicu apsolutnu.
                */
            }
            else
            {
                // Symbol is not defined, add relocation and write placeholder
                this->relocationTable.push_back(ASS_INTERN_RelocTableEntry(
                    symbolName,
                    this->currentSection,
                    this->locationCounter,
                    RelocationType::RELOC_SYMBOL_REL));
                this->writeWord(0);
                return;
            }
        }
    }
    // If symbol not found, add it as an undefined symbol
    this->relocationTable.push_back(ASS_INTERN_RelocTableEntry(
        symbolName,
        this->currentSection,
        this->locationCounter,
        RelocationType::RELOC_SYMBOL_REL));
    this->symbolTable.push_back(ASS_INTERN_SymbolTableEntry(
        /*name=*/symbolName,
        /*value=*/0,
        /*size=*/0,
        /*global=*/false,
        /*type=*/SymbolType::UNKNOWN_TYPE,
        /*section=*/this->currentSection));
    this->writeWord(0);
}
void Assembler::RET_INSTRUCTION()
{
    if (this->currentSection == "UNKNOWN")
    {
        cerr << "Error: Cannot write RET instruction outside of a section." << endl;
        return;
    }

    this->writeWord(0x93FE0FFC); // pop(pc) sp <- sp -4
}
void Assembler::JMP_LITERAL_INSTRUCTION(uint32_t literalValue)
{
    if (this->currentSection == "UNKNOWN")
    {
        cerr << "Error: Cannot write JMP instruction outside of a section." << endl;
        return;
    }
    // JMP instruction code
    this->writeWord(0x30F00FFC); // pc <- PC(koji je na +8B) + displacement (koji je -4B)
    // JMP instruction operand (literal value)
    for (uint32_t byte : ASS_INTERN_SymbolTableEntry::rewrite_in_little_endian(literalValue))
    {
        this->writeByte(static_cast<uint8_t>(byte));
    }
}
void Assembler::JMP_SYMBOL_INSTRUCTION(const string &symbolName)
{
    if (this->currentSection == "UNKNOWN")
    {
        cerr << "Error: Cannot write JMP instruction outside of a section." << endl;
        return;
    }
    this->writeWord(0x38F00FFC);
    // Find the symbol in the symbol table
    for (const auto &sym : symbolTable)
    {
        if (sym.getName() == symbolName)
        {
            if (0) // sym.isDefined())
            {
                // Write the symbol's value as a word
                for (uint32_t byte : ASS_INTERN_SymbolTableEntry::rewrite_in_little_endian(sym.getValue()))
                {
                    this->writeByte(static_cast<uint8_t>(byte));
                }
                return;
            }
            else
            {
                // Symbol is not defined, add relocation and write placeholder
                this->relocationTable.push_back(ASS_INTERN_RelocTableEntry(
                    symbolName,
                    this->currentSection,
                    this->locationCounter,
                    RelocationType::RELOC_SYMBOL_REL));
                this->writeWord(0);
                return;
            }
        }
    }
    // If symbol not found, add it as an undefined symbol
    this->relocationTable.push_back(ASS_INTERN_RelocTableEntry(
        symbolName,
        this->currentSection,
        this->locationCounter,
        RelocationType::RELOC_SYMBOL_REL));
    this->symbolTable.push_back(ASS_INTERN_SymbolTableEntry(
        /*name=*/symbolName,
        /*value=*/0,
        /*size=*/0,
        /*global=*/false,
        /*type=*/SymbolType::UNKNOWN_TYPE,
        /*section=*/this->currentSection));
    this->writeWord(0);
}
void Assembler::BEQ_LITERAL_INSTRUCTION(const uint32_t REG_1, const uint32_t REG_2, const int32_t literalValue)
{
    if (this->currentSection == "UNKNOWN")
    {
        cerr << "Error: Cannot write BEQ instruction outside of a section." << endl;
        return;
    }
    // BEQ instruction code
    this->writeWord(0x31F00FFC | (REG_1 & 0xF) << 16 | (REG_2 & 0xF) << 12); // pc <- SP(koji je na +8B) + displacement (koji je -4B)
    // BEQ instruction operand (literal value)
    for (uint32_t byte : ASS_INTERN_SymbolTableEntry::rewrite_in_little_endian(static_cast<uint32_t>(literalValue)))
    {
        this->writeByte(static_cast<uint8_t>(byte));
    }
}
void Assembler::BEQ_SYMBOL_INSTRUCTION(const uint32_t REG_1, const uint32_t REG_2, const string &symbolName)
{
    if (this->currentSection == "UNKNOWN")
    {
        cerr << "Error: Cannot write BEQ instruction outside of a section." << endl;
        return;
    }
    this->writeWord(0x39F00FFC | (REG_1 & 0xF) << 16 | (REG_2 & 0xF) << 12);
    // Find the symbol in the symbol table
    for (const auto &sym : symbolTable)
    {
        if (sym.getName() == symbolName)
        {
            if (0) // sym.isDefined())
            {
                // Write the symbol's value as a word
                for (uint32_t byte : ASS_INTERN_SymbolTableEntry::rewrite_in_little_endian(sym.getValue()))
                {
                    this->writeByte(static_cast<uint8_t>(byte));
                }
                return;
            }
            else
            {
                // Symbol is not defined, add relocation and write placeholder
                this->relocationTable.push_back(ASS_INTERN_RelocTableEntry(
                    symbolName,
                    this->currentSection,
                    this->locationCounter,
                    RelocationType::RELOC_SYMBOL_REL));
                this->writeWord(0);
                return;
            }
        }
    }
    // If symbol not found, add it as an undefined symbol
    this->relocationTable.push_back(ASS_INTERN_RelocTableEntry(
        symbolName,
        this->currentSection,
        this->locationCounter,
        RelocationType::RELOC_SYMBOL_REL));
    this->symbolTable.push_back(ASS_INTERN_SymbolTableEntry(
        /*name=*/symbolName,
        /*value=*/0,
        /*size=*/0,
        /*global=*/false,
        /*type=*/SymbolType::UNKNOWN_TYPE,
        /*section=*/this->currentSection));
    this->writeWord(0);
}
void Assembler::BNE_LITERAL_INSTRUCTION(const uint32_t REG_1, const uint32_t REG_2, const int32_t literalValue)
{
    if (this->currentSection == "UNKNOWN")
    {
        cerr << "Error: Cannot write BNE instruction outside of a section." << endl;
        return;
    }
    // BNE instruction code
    this->writeWord(0x32F00FFC | (REG_1 & 0xF) << 16 | (REG_2 & 0xF) << 12); // pc <- SP(koji je na +8B) + displacement (koji je -4B)
    // BNE instruction operand (literal value)
    for (uint32_t byte : ASS_INTERN_SymbolTableEntry::rewrite_in_little_endian(static_cast<uint32_t>(literalValue)))
    {
        this->writeByte(static_cast<uint8_t>(byte));
    }
}
void Assembler::BNE_SYMBOL_INSTRUCTION(const uint32_t REG_1, const uint32_t REG_2, const string &symbolName)
{
    if (this->currentSection == "UNKNOWN")
    {
        cerr << "Error: Cannot write BNE instruction outside of a section." << endl;
        return;
    }
    this->writeWord(0x3AF00FFC | (REG_1 & 0xF) << 16 | (REG_2 & 0xF) << 12);
    // Find the symbol in the symbol table
    for (const auto &sym : symbolTable)
    {
        if (sym.getName() == symbolName)
        {
            if (0) // sym.isDefined())
            {
                // Write the symbol's value as a word
                for (uint32_t byte : ASS_INTERN_SymbolTableEntry::rewrite_in_little_endian(sym.getValue()))
                {
                    this->writeByte(static_cast<uint8_t>(byte));
                }
                return;
            }
            else
            {
                // Symbol is not defined, add relocation and write placeholder
                this->relocationTable.push_back(ASS_INTERN_RelocTableEntry(
                    symbolName,
                    this->currentSection,
                    this->locationCounter,
                    RelocationType::RELOC_SYMBOL_REL));
                this->writeWord(0);
                return;
            }
        }
    }
    // If symbol not found, add it as an undefined symbol
    this->relocationTable.push_back(ASS_INTERN_RelocTableEntry(
        symbolName,
        this->currentSection,
        this->locationCounter,
        RelocationType::RELOC_SYMBOL_REL));
    this->symbolTable.push_back(ASS_INTERN_SymbolTableEntry(
        /*name=*/symbolName,
        /*value=*/0,
        /*size=*/0,
        /*global=*/false,
        /*type=*/SymbolType::UNKNOWN_TYPE,
        /*section=*/this->currentSection));
    this->writeWord(0);
}
void Assembler::BGT_LITERAL_INSTRUCTION(const uint32_t REG_1, const uint32_t REG_2, const int32_t literalValue)
{
    if (this->currentSection == "UNKNOWN")
    {
        cerr << "Error: Cannot write BGT instruction outside of a section." << endl;
        return;
    }
    // BGT instruction code
    this->writeWord(0x33F00FFC | (REG_1 & 0xF) << 16 | (REG_2 & 0xF) << 12); // pc <- SP(koji je na +8B) + displacement (koji je -4B)
    // BGT instruction operand (literal value)
    for (uint32_t byte : ASS_INTERN_SymbolTableEntry::rewrite_in_little_endian(static_cast<uint32_t>(literalValue)))
    {
        this->writeByte(static_cast<uint8_t>(byte));
    }
}
void Assembler::BGT_SYMBOL_INSTRUCTION(const uint32_t REG_1, const uint32_t REG_2, const string &symbolName)
{
    if (this->currentSection == "UNKNOWN")
    {
        cerr << "Error: Cannot write BGT instruction outside of a section." << endl;
        return;
    }

    this->writeWord(0x3bF00FFC | (REG_1 & 0xF) << 16 | (REG_2 & 0xF) << 12);

    // Find the symbol in the symbol table
    for (const auto &sym : symbolTable)
    {
        if (sym.getName() == symbolName)
        {
            if (0) // sym.isDefined())
            {
                // Write the symbol's value as a word
                for (uint32_t byte : ASS_INTERN_SymbolTableEntry::rewrite_in_little_endian(sym.getValue()))
                {
                    this->writeByte(static_cast<uint8_t>(byte));
                }
                return;
            }
            else
            {
                // Symbol is not defined, add relocation and write placeholder
                this->relocationTable.push_back(ASS_INTERN_RelocTableEntry(
                    symbolName,
                    this->currentSection,
                    this->locationCounter,
                    RelocationType::RELOC_SYMBOL_REL));
                this->writeWord(0);
                return;
            }
        }
    }
    // If symbol not found, add it as an undefined symbol
    this->relocationTable.push_back(ASS_INTERN_RelocTableEntry(
        symbolName,
        this->currentSection,
        this->locationCounter,
        RelocationType::RELOC_SYMBOL_REL));
    this->symbolTable.push_back(ASS_INTERN_SymbolTableEntry(
        /*name=*/symbolName,
        /*value=*/0,
        /*size=*/0,
        /*global=*/false,
        /*type=*/SymbolType::UNKNOWN_TYPE,
        /*section=*/this->currentSection));
    this->writeWord(0);
}
void Assembler::PUSH_INSTRUCTION(const uint32_t REG)
{
    if (this->currentSection == "UNKNOWN")
    {
        cerr << "Error: Cannot write PUSH instruction outside of a section." << endl;
        return;
    }
    // PUSH instruction code U
    this->writeWord(0x81E00FFC | (REG & 0xF) << 12); // SP <- SP -4; mem[SP] <- regC
    this->writeWord(0x0);
}
void Assembler::POP_INSTRUCTION(const uint32_t REG)
{
    if (this->currentSection == "UNKNOWN")
    {
        cerr << "Error: Cannot write POP instruction outside of a section." << endl;
        return;
    }
    // POP instruction code 
    this->writeWord(0x930E0004 | (REG & 0xF) << 20); // // A <- mem[SP]; SP <- SP + 4
    //this->writeWord(0x0);
}
void Assembler::XCHG_INSTRUCTION(const uint32_t REG_SRC, const uint32_t REG_DST)
{
    this->writeWord(0x40000000 | (REG_SRC & 0xF) << 16 | (REG_DST & 0xF) << 12); // XCHG instruction code
}
void Assembler::ADD_INSTRUCTION(const uint32_t REG_SRC, const uint32_t REG_DST)
{
    this->writeWord(0x50000000 | (REG_SRC & 0xF) << 16 | (REG_DST & 0xF) << 12 | (REG_DST & 0xF) << 20); // ADD instruction code
}
void Assembler::SUB_INSTRUCTION(const uint32_t REG_SRC, const uint32_t REG_DST)
{
    this->writeWord(0x51000000 | (REG_SRC & 0xF) << 16 | (REG_DST & 0xF) << 12 | (REG_DST & 0xF) << 20); // SUB instruction code
}
void Assembler::MUL_INSTRUCTION(const uint32_t REG_SRC, const uint32_t REG_DST)
{
    this->writeWord(0x52000000 | (REG_SRC & 0xF) << 16 | (REG_DST & 0xF) << 12 | (REG_DST & 0xF) << 20); // MUL instruction code
}
void Assembler::DIV_INSTRUCTION(const uint32_t REG_SRC, const uint32_t REG_DST)
{
    this->writeWord(0x53000000 | (REG_SRC & 0xF) << 16 | (REG_DST & 0xF) << 12 | (REG_DST & 0xF) << 20); // DIV instruction code
}
void Assembler::NOT_INSTRUCTION(const uint32_t REG)
{
    this->writeWord(0x60000000 | (REG & 0xF) << 16 | (REG & 0xF) << 20); // NOT instruction code
}
void Assembler::AND_INSTRUCTION(const uint32_t REG_SRC, const uint32_t REG_DST)
{
    this->writeWord(0x61000000 | (REG_SRC & 0xF) << 16 | (REG_DST & 0xF) << 12 | (REG_DST & 0xF) << 20); // AND instruction code
}
void Assembler::OR_INSTRUCTION(const uint32_t REG_SRC, const uint32_t REG_DST)
{
    this->writeWord(0x62000000 | (REG_SRC & 0xF) << 16 | (REG_DST & 0xF) << 12 | (REG_DST & 0xF) << 20); // OR instruction code
}
void Assembler::XOR_INSTRUCTION(const uint32_t REG_SRC, const uint32_t REG_DST)
{
    this->writeWord(0x63000000 | (REG_SRC & 0xF) << 16 | (REG_DST & 0xF) << 12 | (REG_DST & 0xF) << 20); // XOR instruction code
}
void Assembler::SHL_INSTRUCTION(const uint32_t REG_BY, const uint32_t REG_DST)
{
    this->writeWord(0x70000000 | (REG_DST & 0xF) << 16 | (REG_DST & 0xF) << 20 | (REG_BY & 0xF) << 12); // SHL instruction code
}
void Assembler::SHR_INSTRUCTION(const uint32_t REG_BY, const uint32_t REG_DST)
{
    this->writeWord(0x71000000 | (REG_DST & 0xF) << 16 | (REG_DST & 0xF) << 20 | (REG_BY & 0xF) << 12); // SHR instruction code
}

void Assembler::LD_LITERAL_DIRECT_INSTRUCTION(const uint32_t REG, const int32_t literalValue)
{
    if (this->currentSection == "UNKNOWN")
    {
        cerr << "Error: Cannot write LD instruction outside of a section." << endl;
        return;
    }
    // LD instruction code
    this->writeWord(0x920F0FFC | (REG & 0xF) << 20); // Load literal value into register
    // Write the literal value as a word (little endian)
    for (uint32_t byte : ASS_INTERN_SymbolTableEntry::rewrite_in_little_endian(literalValue))
    {
        this->writeByte(static_cast<uint8_t>(byte));
    }
}
void Assembler::LD_SYMBOL_DIRECT_INSTRUCTION(const uint32_t REG, const string &symbolName)
{
    if (this->currentSection == "UNKNOWN")
    {
        cerr << "Error: Cannot write LD instruction outside of a section." << endl;
        return;
    }
    this->writeWord(0x920F0FFC | (REG & 0xF) << 20); // Load symbol value into register
    // Find the symbol in the symbol table
    for (const auto &sym : symbolTable)
    {
        if (sym.getName() == symbolName)
        {
            if (0) // sym.isDefined())
            {
                // Write the symbol's value as a word
                for (uint32_t byte : ASS_INTERN_SymbolTableEntry::rewrite_in_little_endian(sym.getValue()))
                {
                    this->writeByte(static_cast<uint8_t>(byte));
                }
                return;
            }
            else
            {
                // Symbol is not defined, add relocation and write placeholder
                this->relocationTable.push_back(ASS_INTERN_RelocTableEntry(
                    symbolName,
                    this->currentSection,
                    this->locationCounter,
                    RelocationType::RELOC_SYMBOL_REL));
                this->writeWord(0);
                return;
            }
        }
    }
    // If symbol not found, add it as an undefined symbol
    this->relocationTable.push_back(ASS_INTERN_RelocTableEntry(
        symbolName,
        this->currentSection,
        this->locationCounter,
        RelocationType::RELOC_SYMBOL_REL));
    this->symbolTable.push_back(ASS_INTERN_SymbolTableEntry(
        /*name=*/symbolName,
        /*value=*/0,
        /*size=*/0,
        /*global=*/false,
        /*type=*/SymbolType::UNKNOWN_TYPE,
        /*section=*/this->currentSection));
    this->writeWord(0);
}
void Assembler::LD_LITERAL_INDIRECT_INSTRUCTION(const uint32_t REG, const int32_t literalValue)
{
    if (this->currentSection == "UNKNOWN")
    {
        cerr << "Error: Cannot write LD instruction outside of a section." << endl;
        return;
    }
    // LD instruction code
    this->writeWord(0x990F0FFC | (REG & 0xF) << 20); //
    // Write the literal value as a word (little endian)
    for (uint32_t byte : ASS_INTERN_SymbolTableEntry::rewrite_in_little_endian(literalValue))
    {
        this->writeByte(static_cast<uint8_t>(byte));
    }
}
void Assembler::LD_SYMBOL_INDIRECT_INSTRUCTION(const uint32_t REG, const string &symbolName)
{
    if (this->currentSection == "UNKNOWN")
    {
        cerr << "Error: Cannot write LD instruction outside of a section." << endl;
        return;
    }
    this->writeWord(0x990F0FFC | (REG & 0xF) << 20); // Load symbol value into register
    // Find the symbol in the symbol table
    for (const auto &sym : symbolTable)
    {
        if (sym.getName() == symbolName)
        {
            if (0) // sym.isDefined())
            {
                // Write the symbol's value as a word
                for (uint32_t byte : ASS_INTERN_SymbolTableEntry::rewrite_in_little_endian(sym.getValue()))
                {
                    this->writeByte(static_cast<uint8_t>(byte));
                }
                return;
            }
            else
            {
                // Symbol is not defined, add relocation and write placeholder
                this->relocationTable.push_back(ASS_INTERN_RelocTableEntry(
                    symbolName,
                    this->currentSection,
                    this->locationCounter,
                    RelocationType::RELOC_SYMBOL_REL));
                this->writeWord(0);
                return;
            }
        }
    }
    // If symbol not found, add it as an undefined symbol
    this->relocationTable.push_back(ASS_INTERN_RelocTableEntry(
        symbolName,
        this->currentSection,
        this->locationCounter,
        RelocationType::RELOC_SYMBOL_REL));
    this->symbolTable.push_back(ASS_INTERN_SymbolTableEntry(
        /*name=*/symbolName,
        /*value=*/0,
        /*size=*/0,
        /*global=*/false,
        /*type=*/SymbolType::UNKNOWN_TYPE,
        /*section=*/this->currentSection));
    this->writeWord(0);
}
void Assembler::LD_REGISTER_DIRECT_INSTRUCTION(const uint32_t REG_SRC, const uint32_t REG_DST)
{
    if (this->currentSection == "UNKNOWN")
    {
        cerr << "Error: Cannot write LD instruction outside of a section." << endl;
        return;
    }
    // LD instruction code
    this->writeWord(0x91000000 | (REG_SRC & 0xF) << 16 | (REG_DST & 0xF) << 20); // Load value from one register to another
    this->writeWord(0);
}
void Assembler::LD_REGISTER_INDIRECT_INSTRUCTION(const uint32_t REG_DST, const uint32_t REG_SRC)
{
    if (this->currentSection == "UNKNOWN")
    {
        cerr << "Error: Cannot write LD instruction outside of a section." << endl;
        return;
    }
    // LD instruction code
    this->writeWord(0x92000000 | (REG_DST & 0xF) << 16 | (REG_SRC & 0xF) << 20); // Load value from one register to another indirectly
    this->writeWord(0);
}
void Assembler::LD_REGISTER_INDIRECT_DISP_LITERAL_INSTRUCTION(const uint32_t REG_DST, const uint32_t REG_SRC, const int32_t literalValue)
{
    if (literalValue < -2048 || literalValue > 2047)
    {
        cerr << "Error: Literal value out of range for displacement in LD instruction." << endl;
        return;
    }
    if (this->currentSection == "UNKNOWN")
    {
        cerr << "Error: Cannot write LD instruction outside of a section." << endl;
        return;
    }
    // LD instruction code
    this->writeWord(0x92000000 | (REG_DST & 0xF) << 20 | (REG_SRC & 0xF) << 16 | (literalValue & 0xFFF)); //
    this->writeWord(0);
}
void Assembler::LD_REGISTER_INDIRECT_DISP_SYMBOL_INSTRUCTION(const uint32_t REG_DST, const uint32_t REG_SRC, const string &symbolName)
{
    if (currentSection == "UNKNOWN")
    {
        cerr << "Error: Cannot write LD instruction outside of a section." << endl;
        return;
    }
    for (const auto &sym : symbolTable)
    {
        if (sym.getName() == symbolName)
        {
            if (0) // sym.isDefined())
            {
                this->writeWord(0x9600FFFC | (REG_DST & 0xF) << 20 | (REG_SRC & 0xF) << 16);
                for (uint32_t byte : ASS_INTERN_SymbolTableEntry::rewrite_in_little_endian(sym.getValue()))
                {
                    this->writeByte(static_cast<uint8_t>(byte));
                }
                return;
            }
            else
            {
                this->relocationTable.push_back(ASS_INTERN_RelocTableEntry(
                    symbolName,
                    this->currentSection,
                    this->locationCounter,
                    RelocationType::RELOC_MUST_BE_LESS_THAN_12_BIT));
                this->writeWord(0x9600FFFC | (REG_DST & 0xF) << 20 | (REG_SRC & 0xF) << 16);
                this->writeWord(0);
                return;
            }
        }
    }
    // If symbol not found, add it as an undefined symbol
    this->relocationTable.push_back(ASS_INTERN_RelocTableEntry(
        symbolName,
        this->currentSection,
        this->locationCounter,
        RelocationType::RELOC_MUST_BE_LESS_THAN_12_BIT));
    this->symbolTable.push_back(ASS_INTERN_SymbolTableEntry(
        /*name=*/symbolName,
        /*value=*/0,
        /*size=*/0,
        /*global=*/false,
        /*type=*/SymbolType::UNKNOWN_TYPE,
        /*section=*/this->currentSection));
    this->writeWord(0x9600FFFC | (REG_DST & 0xF) << 20 | (REG_SRC & 0xF) << 16);
    this->writeWord(0);
}

void Assembler::ST_LITERAL_INSTRUCTION(const uint32_t REG, const int32_t literalValue)
{
    if (this->currentSection == "UNKNOWN")
    {
        cerr << "Error: Cannot write ST instruction outside of a section." << endl;
        return;
    }
    // ST instruction code
    this->writeWord(0x81F00FFC | (REG & 0xF) << 12); // Store literal value from register
    // Write the literal value as a word (little endian)
    for (uint32_t byte : ASS_INTERN_SymbolTableEntry::rewrite_in_little_endian(literalValue))
    {
        this->writeByte(static_cast<uint8_t>(byte));
    }
}
void Assembler::ST_SYMBOL_INSTRUCTION(const uint32_t REG, const string &symbolName)
{
    if (this->currentSection == "UNKNOWN")
    {
        cerr << "Error: Cannot write ST instruction outside of a section." << endl;
        return;
    }
    this->writeWord(0x81F00FFC | (REG & 0xF) << 12);
    // Find the symbol in the symbol table
    for (const auto &sym : symbolTable)
    {
        if (sym.getName() == symbolName)
        {
            if (0) // sym.isDefined())
            {
                // Write the symbol's value as a word
                for (uint32_t byte : ASS_INTERN_SymbolTableEntry::rewrite_in_little_endian(sym.getValue()))
                {
                    this->writeByte(static_cast<uint8_t>(byte));
                }
                return;
            }
            else
            {
                // Symbol is not defined, add relocation and write placeholder
                this->relocationTable.push_back(ASS_INTERN_RelocTableEntry(
                    symbolName,
                    this->currentSection,
                    this->locationCounter,
                    RelocationType::RELOC_SYMBOL_REL));
                this->writeWord(0);
                return;
            }
        }
    }
    // If symbol not found, add it as an undefined symbol
    this->relocationTable.push_back(ASS_INTERN_RelocTableEntry(
        symbolName,
        this->currentSection,
        this->locationCounter,
        RelocationType::RELOC_SYMBOL_REL));
    this->symbolTable.push_back(ASS_INTERN_SymbolTableEntry(
        /*name=*/symbolName,
        /*value=*/0,
        /*size=*/0,
        /*global=*/false,
        /*type=*/SymbolType::UNKNOWN_TYPE,
        /*section=*/this->currentSection));
    this->writeWord(0);
}
void Assembler::ST_LITERAL_INDIRECT_INSTRUCTION(const uint32_t REG, const int32_t literalValue)
{
    if (this->currentSection == "UNKNOWN")
    {
        cerr << "Error: Cannot write ST instruction outside of a section." << endl;
        return;
    }
    // ST instruction code
    this->writeWord(0x82F00FFC | (REG & 0xF) << 12); // Store literal value from register
    // Write the literal value as a word (little endian)
    for (uint32_t byte : ASS_INTERN_SymbolTableEntry::rewrite_in_little_endian(literalValue))
    {
        this->writeByte(static_cast<uint8_t>(byte));
    }
}
void Assembler::ST_SYMBOL_INDIRECT_INSTRUCTION(const uint32_t REG, const string &symbolName)
{
    if (this->currentSection == "UNKNOWN")
    {
        cerr << "Error: Cannot write ST instruction outside of a section." << endl;
        return;
    }
    this->writeWord(0x82F00FFC | (REG & 0xF) << 12);
    // Find the symbol in the symbol table
    for (const auto &sym : symbolTable)
    {
        if (sym.getName() == symbolName)
        {
            if (0) // sym.isDefined())
            {
                // Write the symbol's value as a word
                for (uint32_t byte : ASS_INTERN_SymbolTableEntry::rewrite_in_little_endian(sym.getValue()))
                {
                    this->writeByte(static_cast<uint8_t>(byte));
                }
                return;
            }
            else
            {
                // Symbol is not defined, add relocation and write placeholder
                this->relocationTable.push_back(ASS_INTERN_RelocTableEntry(
                    symbolName,
                    this->currentSection,
                    this->locationCounter,
                    RelocationType::RELOC_SYMBOL_REL));
                this->writeWord(0);
                return;
            }
        }
    }
    // If symbol not found, add it as an undefined symbol
    this->relocationTable.push_back(ASS_INTERN_RelocTableEntry(
        symbolName,
        this->currentSection,
        this->locationCounter,
        RelocationType::RELOC_SYMBOL_REL));
    this->symbolTable.push_back(ASS_INTERN_SymbolTableEntry(
        /*name=*/symbolName,
        /*value=*/0,
        /*size=*/0,
        /*global=*/false,
        /*type=*/SymbolType::UNKNOWN_TYPE,
        /*section=*/this->currentSection));
    this->writeWord(0);
}
void Assembler::ST_REGISTER_DIRECT_INSTRUCTION(const uint32_t REG_SRC, const uint32_t REG_DST)
{
    if (this->currentSection == "UNKNOWN")
    {
        cerr << "Error: Cannot write ST instruction outside of a section." << endl;
        return;
    }
    // ST instruction code
    this->writeWord(0x8000000 | (REG_SRC & 0xF) << 12 | (REG_DST & 0xF) << 20);
    this->writeWord(0);
}
void Assembler::ST_REGISTER_INDIRECT_INSTRUCTION(const uint32_t REG_DST, const uint32_t REG_SRC)
{
    if (this->currentSection == "UNKNOWN")
    {
        cerr << "Error: Cannot write ST instruction outside of a section." << endl;
        return;
    }
    // ST instruction code
    this->writeWord(0x80000000 | (REG_DST & 0xF) << 20 | (REG_SRC & 0xF) << 12);
    this->writeWord(0);
}
void Assembler::ST_REGISTER_INDIRECT_DISP_LITERAL_INSTRUCTION(const uint32_t REG_DST, const uint32_t REG_SRC, const int32_t literalValue)
{
    if (literalValue < -2048 || literalValue > 2047)
    {
        cerr << "Error: Literal value out of range for displacement in ST instruction." << endl;
        return;
    }
    if (this->currentSection == "UNKNOWN")
    {
        cerr << "Error: Cannot write ST instruction outside of a section." << endl;
        return;
    }
    // ST instruction code
    this->writeWord(0x82000000 | (REG_DST & 0xF) << 20 | (REG_SRC & 0xF) << 12 | (literalValue & 0xFFF));
    this->writeWord(0);
}
void Assembler::ST_REGISTER_INDIRECT_DISP_SYMBOL_INSTRUCTION(const uint32_t REG_DST, const uint32_t REG_SRC, const string &symbolName)
{
    if (this->currentSection == "UNKNOWN")
    {
        cerr << "Error: Cannot write ST instruction outside of a section." << endl;
        return;
    }
    for (const auto &sym : symbolTable)
    {
        if (sym.getName() == symbolName)
        {
            if (0) // sym.isDefined())
            {
                this->writeWord(0x820F0FFC | (REG_DST & 0xF) << 20 | (REG_SRC & 0xF) << 12);
                for (uint32_t byte : ASS_INTERN_SymbolTableEntry::rewrite_in_little_endian(sym.getValue()))
                {
                    this->writeByte(static_cast<uint8_t>(byte));
                }
                return;
            }
            else
            {
                this->relocationTable.push_back(ASS_INTERN_RelocTableEntry(
                    symbolName,
                    this->currentSection,
                    this->locationCounter,
                    RelocationType::RELOC_MUST_BE_LESS_THAN_12_BIT));
                this->writeWord(0x820F0FFC | (REG_DST & 0xF) << 20 | (REG_SRC & 0xF) << 12);
                this->writeWord(0);
                return;
            }
        }
    }
    // If symbol not found, add it as an undefined symbol
    this->relocationTable.push_back(ASS_INTERN_RelocTableEntry(
        symbolName,
        this->currentSection,
        this->locationCounter,
        RelocationType::RELOC_MUST_BE_LESS_THAN_12_BIT));
    this->symbolTable.push_back(ASS_INTERN_SymbolTableEntry(
        /*name=*/symbolName,
        /*value=*/0,
        /*size=*/0,
        /*global=*/false,
        /*type=*/SymbolType::UNKNOWN_TYPE,
        /*section=*/this->currentSection));
    this->writeWord(0x82000000 | (REG_DST & 0xF) << 20 | (REG_SRC & 0xF) << 12);
    this->writeWord(0);
}

void Assembler::CSRRD_INSTRUCTION(const uint32_t CSR, const uint32_t REG)
{
    if (this->currentSection == "UNKNOWN")
    {
        cerr << "Error: Cannot write CSRRD instruction outside of a section." << endl;
        return;
    }
    // CSRRD instruction code
    this->writeWord(0x90000000 | (REG & 0xF) << 20 | (CSR & 0xF) << 16); // Read CSR into register
}
void Assembler::CSRWR_INSTRUCTION(const uint32_t REG, const uint32_t CSR)
{
    if (this->currentSection == "UNKNOWN")
    {
        cerr << "Error: Cannot write CSRWR instruction outside of a section." << endl;
        return;
    }
    // CSRWR instruction code
    this->writeWord(0x94000000 | (CSR & 0xF) << 20 | (REG & 0xF) << 16); // Write register value to CSR
}

void Assembler::patch_relocations()
{
    for (auto &reloc : relocationTable)
    {
        // Find the symbol in the symbol table
        for (const auto &sym : symbolTable)
        {
            if (sym.getName() == reloc.getSymbolName())
            {
                if (sym.isDefined())
                {
                    // Find the section entry
                    for (auto &section : symbolTable)
                    {
                        if (section.getName() == reloc.getSectionName() && section.getType() == SymbolType::SECTION_TYPE)
                        {
                            // Update the code at the offset with the symbol's value (assuming little endian)
                            auto &code = section.getSectionCode();
                            uint32_t value = sym.getValue();
                            uint32_t offset = reloc.getOffset();
                            if (offset + 3 < code.size())
                            {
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

extern int yyparse();
extern FILE *yyin;
int lineNumber = 1;

void Assembler::parse(const string &fileName, const string &outputFileName)
{

    yyin = fopen(fileName.c_str(), "r");
    if (!yyin)
    {
        cerr << "Error opening file: " << fileName << endl;
        return;
    }

    fseek(yyin, 0, SEEK_SET);

    // Start parsing
    int result = yyparse();

    this->symbolTableWriteLine();
    this->relocationTableWriteLine();
    this->codeWriteLine();

    if (result != 0)
    {
        cerr << "Parsing failed with error code: " << result << endl;
    }
    else
    {
        cout << "Parsing completed successfully." << endl;
    }

    fclose(yyin);

    cout << "Making mini elf file..." << endl;

    this->make_mini_elf_file(outputFileName);

    cout << "Done." << endl;
}

void Assembler::make_mini_elf_file(string outputFileName)
{
    this->prepare_code_dump();
    this->prepare_name_table_dump();
    this->prepare_symbol_table_dump();
    this->prepare_relocation_table_dump();

    // Create ELF header
    MiniHeaderMATA header;
    header.code_offset = sizeof(MiniHeaderMATA);
    header.name_offset = header.code_offset + this->code_allMATA.size() * sizeof(uint8_t);
    header.sym_offset = header.name_offset + this->nameTableMATA.size() * sizeof(char);
    header.reloc_offset = header.sym_offset + this->symbolTableMATA.size() * sizeof(SymbolTableEntryMATA);
    header.reloc_end_offset = header.reloc_offset + this->relocationTableMATA.size() * sizeof(RelocationTableEntryMATA);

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
    for (const auto &byte : this->code_allMATA)
    {
        elfFile.put(static_cast<char>(byte));
    }
    for (const char &ch : this->nameTableMATA)
    {
        elfFile.put(ch);
    }
    for (const auto &entry : this->symbolTableMATA)
    {
        const uint8_t *entry_bytes = reinterpret_cast<const uint8_t *>(&entry);
        for (size_t i = 0; i < sizeof(SymbolTableEntryMATA); ++i)
        {
            elfFile.put(entry_bytes[i]);
        }
    }
    for (const auto &entry : this->relocationTableMATA)
    {
        if (this->relocationTableMATA.size() == 0)
            break;
        const uint8_t *entry_bytes = reinterpret_cast<const uint8_t *>(&entry);
        for (size_t i = 0; i < sizeof(RelocationTableEntryMATA); ++i)
        {
            elfFile.put(entry_bytes[i]);
        }
    }

    elfFile.close();
}

unique_ptr<Assembler> as;
int main(int argc, char *argv[])
{

    if (argc < 2)
    {
        cerr << "Usage: " << argv[0] << " [-o output_file] input_file" << endl;
        return 1;
    }

    string inputFile;
    string outputFile = "output.o";

    if (argc == 2)
    {
        inputFile = argv[1];
    }
    else if (argc == 4 && string(argv[1]) == "-o")
    {
        outputFile = argv[2];
        inputFile = argv[3];
    }
    else
    {
        cerr << "Usage: " << argv[0] << " [-o output_file] input_file" << endl;
        return 1;
    }
    string test_name = inputFile;

    as = make_unique<Assembler>();
    as->parse(inputFile);

    // Rename output file if needed
    if (outputFile != "output.o")
    {
        std::rename("output.o", outputFile.c_str());
    }
}