#include <iostream>
#include <cstdint>
#include <fstream>

using namespace std;

constexpr int KB = 1024;
constexpr int bit = 1;
constexpr unsigned FONTSET_START_ADDRESS = 0x50;
constexpr unsigned FONTSET_SIZE = 80;
constexpr unsigned START_ADDRESS = 0x200;


struct Chip8 {
    uint8_t registers[16]{};
    uint8_t memory[4*KB] = {};
    uint16_t index{};
    uint16_t pc;
    uint16_t stack[16]{};
    uint8_t sp{};
    uint8_t delayTimer{};
    uint8_t soundTimer{};
    bool inputKeys[16]{};
    bool display[32][64]{};

    uint8_t fontset[FONTSET_SIZE] ={0xF0, 0x90, 0x90, 0x90, 0xF0, // 0
                          0x20, 0x60, 0x20, 0x20, 0x70, // 1
                          0xF0, 0x10, 0xF0, 0x80, 0xF0, // 2
                          0xF0, 0x10, 0xF0, 0x10, 0xF0, // 3
                          0x90, 0x90, 0xF0, 0x10, 0x10, // 4
                          0xF0, 0x80, 0xF0, 0x10, 0xF0, // 5
                          0xF0, 0x80, 0xF0, 0x90, 0xF0, // 6
                          0xF0, 0x10, 0x20, 0x40, 0x40, // 7
                          0xF0, 0x90, 0xF0, 0x90, 0xF0, // 8
                          0xF0, 0x90, 0xF0, 0x10, 0xF0, // 9
                          0xF0, 0x90, 0xF0, 0x90, 0x90, // A
                          0xE0, 0x90, 0xE0, 0x90, 0xE0, // B
                          0xF0, 0x80, 0x80, 0x80, 0xF0, // C
                          0xE0, 0x90, 0x90, 0x90, 0xE0, // D
                          0xF0, 0x80, 0xF0, 0x80, 0xF0, // E
                          0xF0, 0x80, 0xF0, 0x80, 0x80  // F
                        };

    Chip8() {
        pc = START_ADDRESS;

        for (unsigned int i  = 0; i < FONTSET_SIZE; i++) {
            memory[FONTSET_START_ADDRESS + i] = fontset[i];
        }
    }

    bool LoadROM(std::string &filename) {
        ifstream myFile;
        myFile.open(filename, ios::binary | ios::ate);

        if (!myFile.is_open()) {
            cerr<<"Error opening the file";
            return false;
        }

        unsigned int sizeOfFile = myFile.tellg();

        if (sizeOfFile > sizeof(memory) - START_ADDRESS) {
            return false;
        }

        myFile.seekg(0, ios::beg);
        myFile.read(reinterpret_cast<istream::char_type *>(&memory[START_ADDRESS]), sizeOfFile);
        myFile.close();

        return true;
    }

};

int main() {
    Chip8 chip8 = Chip8();
    cout<<sizeof(chip8.memory) - START_ADDRESS;

    return 0;
}