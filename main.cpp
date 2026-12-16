#include <iostream>
#include <cstdint>
#include <fstream>
#include <ctime>
#include <cstdlib>

using namespace std;

constexpr int KB = 1024;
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
        sp = 0;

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
            cerr<<"File is too big!!!";
            return false;
        }

        myFile.seekg(0, ios::beg);
        myFile.read(reinterpret_cast<istream::char_type *>(&memory[START_ADDRESS]), sizeOfFile);
        myFile.close();

        return true;
    }

    bool Cycle() {
        const uint16_t opcode = Fetch();

        const uint8_t x = (opcode & 0x0F00) >> 8;
        const uint8_t y = (opcode & 0x00F0) >> 4;
        const uint8_t nn = (opcode & 0x00FF);
        const uint8_t n = (opcode & 0x000F);

        switch ((opcode & 0xF000) >> 12) {
            case 0x0:
                if ((opcode & 0x0FFF) == 0x00E0) {
                    disp_clear();
                }else if ((opcode & 0x0FFF) == 0x00EE) {
                    if (sp == 0) {
                        cerr<<"Stack underflow!!!";
                        return false;
                    }
                    sp--;
                    pc = stack[sp];
                    stack[sp] = 0;
                }else {
                    cerr<<"Unknown instruction: "<< std::hex << opcode;
                    return false;
                }
                break;
            case 0x1: {
                uint16_t temp = opcode & 0x0FFF;
                pc = temp;
                break;
            }
            case 0x2:
                if (sp == 16) {
                    cerr << "Stack Overflow!!!";
                    return false;
                }
                stack[sp] = pc;
                sp++;
                pc = 0x0FFF & opcode;
                break;
            case 0x3:
                if (registers[x] == nn) pc+=2;
                break;
            case 0x4:
                if (registers[x] != nn) pc+=2;
                break;
            case 0x5:
                if (registers[x] == registers[y]) pc+=2;
                break;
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
                case 0x5: {
                    auto temp = static_cast<int16_t>(registers[x] - registers[y]);
                    registers[x] -= registers[y];
                    if (temp < 0) {
                        registers[0xF] = 0;
                        break;
                    }
                    registers[0xF] = 1;
                    break;
                }
                case 0x6: {
                    uint8_t temp = registers[x];
                    registers[x] >>= 1;
                    registers[0xF] = temp & 0x00000001;
                    break;
                }
                case 0x7: {
                    auto temp = static_cast<int16_t>(registers[y] - registers[x]);
                    registers[x] = registers[y] - registers[x];
                    if (temp < 0) {
                        registers[0xF] = 0;
                        break;
                    }
                    registers[0xF] = 1;
                    break;
                }
                case 0xE: {
                    uint8_t temp = registers[x];
                    registers[x] <<= 1;
                    registers[0xF] = (temp & 0x80) >> 7;
                    break;
                }
                default:
                        break;
                }
                break;
            case 0x9:
                if (registers[x] != registers[y]) pc += 2;
                break;
            case 0xA:
                index = opcode & 0x0FFF;
                break;
            case 0xB:
                pc = registers[0] + (opcode & 0x0FFF);
                break;
            case 0xC: {
                registers[x] = rand() & nn;
                break;
            }
            case 0xD: {
                uint8_t xPos = registers[x] % 64;
                uint8_t yPos = registers[y] % 32;

                registers[0xF] = 0;

                for (int i = 0; i < n; i++) {
                    uint8_t temp = memory[index + i];
                    if (yPos + i >= 32) break;
                     for (int j = 0; j < 8; j++){
                         if (xPos + j >= 64) break;
                         if ((temp & 0x80) == 0) {
                             temp <<= 1;
                             continue;
                         }
                         if (display[yPos + i][xPos + j] == true) {
                            display[yPos + i][xPos + j] = false;
                            registers[0xF] = 1;
                         }else {
                            display[yPos + i][xPos + j] = true;
                         }
                         temp <<= 1;
                    }
                }
                break;
            }
            case 0xE:
                if ((opcode & 0x00FF) == 0x009E) {
                    if (inputKeys[registers[x] % 16]) pc +=2;
                    break;
                }

                if ((opcode & 0x00FF) == 0x00A1) {
                    if (!inputKeys[registers[x] % 16]) pc +=2;
                    break;
                }
                break;
            case 0xF:
                switch (nn) {
                    case 0x07:
                        registers[x] = delayTimer;
                        break;
                    case 0x0A: {
                        bool found = false;

                        for (int i = 0; i <= 0xF; i++) {
                            if (inputKeys[i]) {
                                registers[x] = i;
                                found = true;
                                break;
                            }
                        }
                        if (!found) {
                            pc-=2;
                        }
                        break;
                    }
                    case 0x15:
                        delayTimer = registers[x];
                        break;
                    case 0x18:
                        soundTimer = registers[x];
                        break;
                    case 0x1E:
                        index += registers[x];
                        break;
                    case 0x29:
                        index = FONTSET_START_ADDRESS + (5 * (registers[x] & 0xF));
                        break;
                    case 0x33: {
                        uint8_t temp = registers[x];
                        memory[index + 2] = temp % 10;
                        temp /= 10;
                        memory[index + 1] = temp % 10;
                        temp /= 10;
                        memory[index] = temp % 10;
                        break;
                    }
                    case 0x55:
                        for (int i = 0; i <= x; i++) {
                            memory[index + i] = registers[i];
                        }
                        break;
                    case 0x65:
                        for (int i = 0; i <= x; i++) {
                            registers[i] = memory[index + i];
                        }
                        break;
                    default:
                        cerr << "opcode : " << std::hex << opcode;
                        return false;
                }
                break;
            default:
                return false;
                break;
        }
        return true;
    }

    uint16_t Fetch() {
        uint16_t opcode = static_cast<uint16_t>(memory[pc]) << 8 | memory[pc + 1];
        pc += 2;
        return opcode;
    }

    void disp_clear() {
        for (int i = 0; i < 32; i++) {
            for (int j = 0; j < 64; j++) {
                display[i][j] = false;
            }
        }
    }
};

int main() {
    Chip8 chip8 = Chip8();
    string file = "../test.ch8";
    std::srand(static_cast<unsigned int>(std::time(nullptr)));

    if (chip8.LoadROM(file)) {
        bool continueLoop = true;

        while (continueLoop) {
            continueLoop = chip8.Cycle();
        }
    }else {
        cerr << "Couldn't load the ROM";
    }

    return 0;
}