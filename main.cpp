#include <iostream>
#include <fstream>
#include <SDL2/SDL.h>
#include <cstdint>
#include <string>
#include <cstdlib>
#include <ctime>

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
        std::ifstream myFile;
        myFile.open(filename, std::ios::binary | std::ios::ate);

        if (!myFile.is_open()) {
            std::cerr<<"Error opening the file";
            return false;
        }

        unsigned int sizeOfFile = myFile.tellg();

        if (sizeOfFile > sizeof(memory) - START_ADDRESS) {
            std::cerr<<"File is too big!!!";
            return false;
        }

        myFile.seekg(0, std::ios::beg);
        myFile.read(reinterpret_cast<std::istream::char_type *>(&memory[START_ADDRESS]), sizeOfFile);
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
                        std::cerr<<"Stack underflow!!!";
                        return false;
                    }
                    sp--;
                    pc = stack[sp];
                    stack[sp] = 0;
                }else {
                    std::cerr<<"Unknown instruction: "<< std::hex << opcode;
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
                    std::cerr << "Stack Overflow!!!";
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


                    std::cout << "key check: key " << std::hex << (int)registers[x]
                              << " pressed=" << inputKeys[registers[x] % 16] << '\n';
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
                        std::cerr << "opcode : " << std::hex << opcode;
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

struct SdlSetup {
    SDL_Window* window = nullptr;
    SDL_Renderer* renderer = nullptr;
    static constexpr int SCALE = 10;

    bool init() {
        if (SDL_Init(SDL_INIT_VIDEO) != 0) {
            std::cerr << "SDL_Init failed: " << SDL_GetError() << std::endl;
            return false;
        }
        window = SDL_CreateWindow("Chip8", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                                  64 * SCALE, 32 * SCALE, SDL_WINDOW_SHOWN);
        if (!window) {
            std::cerr << "Window failed: " << SDL_GetError() << std::endl;
            return false;
        }
        renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);
        if (!renderer) {
            std::cerr << "Renderer failed: " << SDL_GetError() << std::endl;
            return false;
        }
        return true;
    }

    void draw(const bool display[32][64]) {
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        SDL_RenderClear(renderer);
        SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);

        for (int y = 0; y < 32; y++) {
            for (int x = 0; x < 64; x++) {
                if (display[y][x]) {
                    SDL_Rect r{x * SCALE, y * SCALE, SCALE, SCALE};
                    SDL_RenderFillRect(renderer, &r);
                }
            }
        }
        SDL_RenderPresent(renderer);
    }

    // returns false if the user wants to quit
    bool handleInput(bool keys[16]) {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) return false;
            if (e.type == SDL_KEYDOWN || e.type == SDL_KEYUP) {
                bool down = (e.type == SDL_KEYDOWN);
                if (e.key.keysym.sym == SDLK_ESCAPE) return false;
                switch (e.key.keysym.sym) {
                    case SDLK_1: keys[0x1] = down; break;
                    case SDLK_2: keys[0x2] = down; break;
                    case SDLK_3: keys[0x3] = down; break;
                    case SDLK_4: keys[0xC] = down; break;
                    case SDLK_q: keys[0x4] = down; break;
                    case SDLK_w: keys[0x5] = down; break;
                    case SDLK_e: keys[0x6] = down; break;
                    case SDLK_r: keys[0xD] = down; break;
                    case SDLK_a: keys[0x7] = down; break;
                    case SDLK_s: keys[0x8] = down; break;
                    case SDLK_d: keys[0x9] = down; break;
                    case SDLK_f: keys[0xE] = down; break;
                    case SDLK_z: keys[0xA] = down; break;
                    case SDLK_x: keys[0x0] = down; break;
                    case SDLK_c: keys[0xB] = down; break;
                    case SDLK_v: keys[0xF] = down; break;
                }
            }
        }
        return true;
    }

    void close() {
        if (renderer) SDL_DestroyRenderer(renderer);
        if (window) SDL_DestroyWindow(window);
        SDL_Quit();
    }
};
int main(int argc, char** args) {
    SdlSetup sdl;
    if (!sdl.init()) return 1;

    Chip8 chip8;
    std::string file = "../Breakout [Carmelo Cortez, 1979].ch8";
    std::srand(static_cast<unsigned>(std::time(nullptr)));

    if (!chip8.LoadROM(file)) {
        std::cerr << "Couldn't load the ROM\n";
        sdl.close();
        return 1;
    }

    constexpr int CYCLES_PER_FRAME = 10;  // ~600 instructions/sec at 60 fps
    bool running = true;

    while (running) {
        Uint32 frameStart = SDL_GetTicks();

        running = sdl.handleInput(chip8.inputKeys);

        for (int i = 0; i < CYCLES_PER_FRAME && running; i++) {
            running = chip8.Cycle();
        }

        if (chip8.delayTimer > 0) chip8.delayTimer--;
        if (chip8.soundTimer > 0) chip8.soundTimer--;

        sdl.draw(chip8.display);

        Uint32 elapsed = SDL_GetTicks() - frameStart;
        if (elapsed < 16) SDL_Delay(16 - elapsed);
    }

    sdl.close();
    return 0;
}