#include "compiler.hpp"
#include <iostream>
#include <fstream>
#include <unordered_map>
#include <cmath>
#include <chrono>

void runB20(const std::vector<uint8_t>& bin, const std::string& password) {
    if (bin.size() < 16 || bin[0] != 'B' || bin[1] != '2' || bin[2] != '0' || bin[3] != 'X') {
        std::cerr << "[Seguranca] Formato invalido!\n"; return;
    }
    uint64_t seed = 0;
    for (int i = 0; i < 8; i++) seed |= (static_cast<uint64_t>(bin[4 + i]) << (i * 8));
    uint32_t saved = 0, calc = 0x12345678;
    for (int i = 0; i < 4; i++) saved |= (static_cast<uint32_t>(bin[12 + i]) << (i * 8));
    for (size_t i = 16; i < bin.size(); i++) calc = std::rotl(calc, 5) ^ bin[i];
    if (saved != calc) { std::cerr << "[ANTI-TAMPER] Arquivo adulterado!\n"; return; }

    CipherEngine eng(password, seed);
    double stack[64]; int sp = 0;
    std::unordered_map<std::string, double> vars;
    size_t ip = 16;
    struct Loop { size_t ip; int count; uint64_t state; };
    std::vector<Loop> loops;

    while (ip < bin.size()) {
        Op op = static_cast<Op>(bin[ip++] ^ eng.nextMask());
        switch (op) {
            case OP_JUNK:  ip++; break;
            case OP_CONST: stack[sp++] = readNumber(bin, ip, eng); break;
            case OP_LOAD:  stack[sp++] = vars[readString(bin, ip, eng)]; break;
            case OP_STORE: vars[readString(bin, ip, eng)] = stack[--sp]; break;
            case OP_ADD:   { double b = stack[--sp]; stack[sp - 1] += b; break; }
            case OP_SUB:   { double b = stack[--sp]; stack[sp - 1] -= b; break; }
            case OP_MUL:   { double b = stack[--sp]; stack[sp - 1] *= b; break; }
            case OP_DIV:   { double b = stack[--sp]; stack[sp - 1] /= b; break; }
            case OP_SQRT:  stack[sp - 1] = std::sqrt(stack[sp - 1]); break;
            case OP_SIN:   stack[sp - 1] = std::sin(stack[sp - 1]); break;
            case OP_COS:   stack[sp - 1] = std::cos(stack[sp - 1]); break;
            case OP_LOOP:  { int c = static_cast<int>(readNumber(bin, ip, eng)); loops.push_back({ip, c, eng.state}); break; }
            case OP_ENDL:  {
                if (--loops.back().count > 0) { ip = loops.back().ip; eng.state = loops.back().state; }
                else loops.pop_back();
                break;
            }
            case OP_IF_GE: {
                double b = stack[--sp], a = stack[--sp];
                if (!(a >= b)) {
                    while (ip < bin.size()) {
                        Op sOp = static_cast<Op>(bin[ip++] ^ eng.nextMask());
                        if (sOp == OP_ENDIF) break;
                        if (sOp == OP_JUNK) ip++;
                        else if (sOp == OP_CONST || sOp == OP_LOOP) { ip += 8; eng.nextMask64(); }
                        else if (sOp == OP_LOAD || sOp == OP_STORE || sOp == OP_PRINT) {
                            uint8_t len = bin[ip++] ^ eng.nextMask();
                            for (uint8_t k = 0; k < len; k++) { ip++; eng.nextMask(); }
                        }
                    }
                }
                break;
            }
            case OP_ENDIF: break;
            case OP_PRINT: { std::string lbl = readString(bin, ip, eng); std::cout << "[B-20 PRO] " << lbl << " = " << stack[--sp] << "\n"; break; }
            case OP_HALT:  return;
            default: std::cerr << "[Erro B-20] Senha incorreta ou sinal bloqueado!\n"; return;
        }
    }
}

int main(int argc, char* argv[]) {
    if (argc < 4) { std::cout << "Uso: ./b20 build in.b out.b20 SENHA | ./b20 run out.b20 SENHA\n"; return 1; }
    std::string mode = argv[1];
    if (mode == "build") {
        std::ifstream in(argv[2]); std::stringstream buf; buf << in.rdbuf();
        auto bin = compileB20(buf.str(), argv[4]);
        std::ofstream out(argv[3], std::ios::binary);
        out.write(reinterpret_cast<const char*>(bin.data()), bin.size());
        std::cout << "[B-20 PRO] Compilado e blindado (" << bin.size() << " bytes)\n";
    } else if (mode == "run") {
        std::ifstream in(argv[2], std::ios::binary);
        std::vector<uint8_t> bin;
        char ch; while (in.get(ch)) bin.push_back(static_cast<uint8_t>(ch));
        auto t1 = std::chrono::high_resolution_clock::now();
        runB20(bin, argv[3]);
        auto t2 = std::chrono::high_resolution_clock::now();
        std::cout << "Velocidade B-20 PRO: " << std::chrono::duration_cast<std::chrono::microseconds>(t2 - t1).count() << " us\n";
    }
    return 0;
}
