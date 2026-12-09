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

    void Cycle() {
        uint16_t opcode = Fetch();

        uint8_t x = (opcode & 0x0F00) >> 8;
        uint8_t y = (opcode & 0x00F0) >> 4;
        uint8_t nn = (opcode & 0x00FF);
        uint8_t n = (opcode & 0x000F);
        uint8_t instruction = (opcode & 0xF000) >> 12;

        switch (instruction) {
            case 0x0:
                if (n == 0x0) disp_clear();
                if (n == 0xE) {

                }
                break;
            case 0x1: {
                uint16_t temp = opcode & 0x0FFF;
                pc = temp;
                break;
            }
            case 0x2:

            case 0x6:
                registers[x] = nn;
                break;
            case 0x7:
                registers[x] += nn;
                break;
            case 0x8:
                switch (n) {
                    case 0x0:
                        registers[x] = registers[y];
                        break;
                    case 0x1:
                        registers[x] |= registers[y];
                        break;
                    case 0x2:
                        registers[x] &= registers[y];
                        break;
                    case 0x3:
                        registers[x] ^= registers[y];
                        break;
                    case 0x4: {
                        uint16_t temp = registers[x] + registers[y];
                        registers[x] = temp;
                        if (temp > 255) {
                            registers[0xF] = 1;
                            break;
                        }
                        registers[0xF] = 0;
                        break;
                    }
                    case 0x5:
                        if (registers[x] >= registers[y]) registers[0xF] = 1;
                        else registers[0xF] = 0;
                        registers[x] -= registers[y];
                        break;
                    case 0x6:
                        registers[0xF] = (registers[x] & 0x01);
                        registers[x] >>= 1;
                        break;
                    case 0x7:
                        if (registers[x] <= registers[y]) registers[0xF] = 1;
                        else registers[0xF] = 0;
                        registers[x] = registers[y] - registers[x];
                        break;
                    case 0xE:
                        registers[0xF] = (registers[x] & 0x80) >> 7;
                        registers[x] <<= 1;
                        break;
                }
                break;
            case 0x9:
                if (registers[x] != registers[y]) pc += 2;
                break;




        }

    }

    uint16_t Fetch() {
        uint16_t opcode = static_cast<uint16_t>(memory[pc]) << 8 | memory[pc + 1];
        pc += 2;
        return opcode;
    }

    void disp_clear() {

    }


};

int main() {
    Chip8 chip8 = Chip8();
    string file = "../test.ch8";
    chip8.LoadROM(file);
    chip8.Cycle();

    return 0;
}