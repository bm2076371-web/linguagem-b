#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <unordered_map>
#include <cmath>
#include <chrono>
#include <cstdint>
#include <cstring>
#include <bit>
#include <random>

enum Op : uint8_t {
    OP_CONST = 0x10, OP_LOAD  = 0x20, OP_STORE = 0x30,
    OP_ADD   = 0x40, OP_SUB   = 0x50, OP_MUL   = 0x60, OP_DIV   = 0x70,
    OP_SQRT  = 0x80, OP_SIN   = 0x90, OP_COS   = 0xA0,
    OP_LOOP  = 0xB0, OP_ENDL  = 0xC0, OP_IF_GE = 0xD0, OP_ENDIF = 0xE0,
    OP_JUNK  = 0x05,
    OP_PRINT = 0xF1, OP_HALT  = 0xFF
};

struct CipherEngine {
    uint64_t state;

    CipherEngine(const std::string& password, uint64_t seed) {
        uint64_t hash = 0xCBF29CE484222325ULL;
        for (char c : password) {
            hash ^= static_cast<uint8_t>(c);
            hash *= 0x100000001B3ULL;
        }
        state = hash ^ seed;
    }

    uint8_t nextMask() {
        state = state * 6364136223846793005ULL + 1442695040888963407ULL;
        return static_cast<uint8_t>((state >> 32) & 0xFF);
    }

    uint64_t nextMask64() {
        state = state * 6364136223846793005ULL + 1442695040888963407ULL;
        return state;
    }
};

void writeNumber(std::vector<uint8_t>& bin, double val, CipherEngine& eng) {
    uint64_t raw;
    std::memcpy(&raw, &val, sizeof(double));
    uint64_t mask = eng.nextMask64();
    int rot = (mask & 63);
    uint64_t enc = std::rotl(raw, rot) ^ mask;
    for (int i = 0; i < 8; i++) {
        bin.push_back((enc >> (i * 8)) & 0xFF);
    }
}

double readNumber(const std::vector<uint8_t>& bin, size_t& ip, CipherEngine& eng) {
    uint64_t enc = 0;
    for (int i = 0; i < 8; i++) {
        enc |= (static_cast<uint64_t>(bin[ip++]) << (i * 8));
    }
    uint64_t mask = eng.nextMask64();
    int rot = (mask & 63);
    uint64_t raw = std::rotr(enc ^ mask, rot);
    double val;
    std::memcpy(&val, &raw, sizeof(double));
    return val;
}

void writeString(std::vector<uint8_t>& bin, const std::string& s, CipherEngine& eng) {
    uint8_t len = static_cast<uint8_t>(s.size());
    bin.push_back(len ^ eng.nextMask());
    for (char c : s) {
        bin.push_back(static_cast<uint8_t>(c) ^ eng.nextMask());
    }
}

std::string readString(const std::vector<uint8_t>& bin, size_t& ip, CipherEngine& eng) {
    uint8_t len = bin[ip++] ^ eng.nextMask();
    std::string s(len, '\0');
    for (size_t i = 0; i < len; i++) {
        s[i] = static_cast<char>(bin[ip++] ^ eng.nextMask());
    }
    return s;
}

std::vector<uint8_t> compileB20(const std::string& source, const std::string& password) {
    std::random_device rd;
    uint64_t seed = (static_cast<uint64_t>(rd()) << 32) | rd();
    CipherEngine eng(password, seed);

    std::vector<uint8_t> body;
    std::mt19937 rng(static_cast<uint32_t>(seed));

    auto emitOp = [&](Op op) {
        if ((rng() % 4) == 0) {
            body.push_back(static_cast<uint8_t>(OP_JUNK) ^ eng.nextMask());
            body.push_back(static_cast<uint8_t>(rng() & 0xFF));
        }
        body.push_back(static_cast<uint8_t>(op) ^ eng.nextMask());
    };

    auto emitVal = [&](const std::string& tok) {
        try {
            size_t idx;
            double num = std::stod(tok, &idx);
            if (idx == tok.size()) {
                emitOp(OP_CONST);
                writeNumber(body, num, eng);
                return;
            }
        } catch (...) {}
        emitOp(OP_LOAD);
        writeString(body, tok, eng);
    };

    std::istringstream stream(source);
    std::string line;
    while (std::getline(stream, line)) {
        size_t f = line.find_first_not_of(" \t");
        if (f == std::string::npos) continue;
        line = line.substr(f);
        if (line.substr(0, 2) == "--") continue;

        std::istringstream iss(line);
        std::string cmd;
        iss >> cmd;

        if (cmd == "let") {
            std::string name, eq, v1, op, v2;
            iss >> name >> eq >> v1;
            if (iss >> op >> v2) {
                emitVal(v1); emitVal(v2);
                if (op == "+") emitOp(OP_ADD);
                else if (op == "-") emitOp(OP_SUB);
                else if (op == "*") emitOp(OP_MUL);
                else if (op == "/") emitOp(OP_DIV);
            } else {
                emitVal(v1);
            }
            emitOp(OP_STORE);
            writeString(body, name, eng);
        } else if (cmd == "math") {
            std::string name, eq, fn, arg;
            iss >> name >> eq >> fn >> arg;
            emitVal(arg);
            if (fn == "sqrt") emitOp(OP_SQRT);
            else if (fn == "sin") emitOp(OP_SIN);
            else if (fn == "cos") emitOp(OP_COS);
            emitOp(OP_STORE);
            writeString(body, name, eng);
        } else if (cmd == "repeat") {
            double n; iss >> n;
            emitOp(OP_LOOP);
            writeNumber(body, n, eng);
        } else if (cmd == "end") {
            emitOp(OP_ENDL);
        } else if (cmd == "if_ge") {
            std::string v1, v2; iss >> v1 >> v2;
            emitVal(v1); emitVal(v2);
            emitOp(OP_IF_GE);
        } else if (cmd == "endif") {
            emitOp(OP_ENDIF);
        } else if (cmd == "print") {
            std::string name; iss >> name;
            emitVal(name);
            emitOp(OP_PRINT);
            writeString(body, name, eng);
        }
    }
    emitOp(OP_HALT);

    uint32_t checksum = 0x12345678;
    for (uint8_t b : body) checksum = std::rotl(checksum, 5) ^ b;

    std::vector<uint8_t> finalBin = {'B', '2', '0', 'X'};
    for (int i = 0; i < 8; i++) finalBin.push_back((seed >> (i * 8)) & 0xFF);
    for (int i = 0; i < 4; i++) finalBin.push_back((checksum >> (i * 8)) & 0xFF);
    finalBin.insert(finalBin.end(), body.begin(), body.end());
    return finalBin;
}

void runB20(const std::vector<uint8_t>& bin, const std::string& password) {
    if (bin.size() < 16 || bin[0] != 'B' || bin[1] != '2' || bin[2] != '0' || bin[3] != 'X') {
        std::cerr << "[Seguranca B-20] Formato invalido!\n";
        return;
    }

    uint64_t seed = 0;
    for (int i = 0; i < 8; i++) seed |= (static_cast<uint64_t>(bin[4 + i]) << (i * 8));

    uint32_t savedCheck = 0;
    for (int i = 0; i < 4; i++) savedCheck |= (static_cast<uint32_t>(bin[12 + i]) << (i * 8));

    uint32_t calcCheck = 0x12345678;
    for (size_t i = 16; i < bin.size(); i++) calcCheck = std::rotl(calcCheck, 5) ^ bin[i];

    if (savedCheck != calcCheck) {
        std::cerr << "[ALERTA ANTI-TAMPER] O arquivo .b20 foi modificado ou corrompido!\n";
        return;
    }

    CipherEngine eng(password, seed);
    double stack[64];
    int sp = 0;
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
            case OP_LOOP: {
                int c = static_cast<int>(readNumber(bin, ip, eng));
                loops.push_back({ip, c, eng.state});
                break;
            }
            case OP_ENDL: {
                if (--loops.back().count > 0) {
                    ip = loops.back().ip;
                    eng.state = loops.back().state;
                } else {
                    loops.pop_back();
                }
                break;
            }
            case OP_IF_GE: {
                double b = stack[--sp];
                double a = stack[--sp];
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
            case OP_PRINT: {
                std::string label = readString(bin, ip, eng);
                std::cout << "[B-20 PRO] " << label << " = " << stack[--sp] << "\n";
                break;
            }
            case OP_HALT: return;
            default:
                std::cerr << "[Erro B-20] Senha incorreta ou sinal corrompido!\n";
                return;
        }
    }
}

int main(int argc, char* argv[]) {
    if (argc < 4) {
        std::cout << "Uso:\n"
                  << "  ./b20 build entrada.b saida.b20 SUA_SENHA\n"
                  << "  ./b20 run saida.b20 SUA_SENHA\n";
        return 1;
    }

    std::string mode = argv[1];
    if (mode == "build") {
        std::ifstream in(argv[2]);
        std::stringstream buf; buf << in.rdbuf();
        auto bin = compileB20(buf.str(), argv[4]);

        std::ofstream out(argv[3], std::ios::binary);
cat << 'EOF' > b20.cpp
#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <unordered_map>
#include <cmath>
#include <chrono>
#include <cstdint>
#include <cstring>
#include <bit>
#include <random>

enum Op : uint8_t {
    OP_CONST = 0x10, OP_LOAD  = 0x20, OP_STORE = 0x30,
    OP_ADD   = 0x40, OP_SUB   = 0x50, OP_MUL   = 0x60, OP_DIV   = 0x70,
    OP_SQRT  = 0x80, OP_SIN   = 0x90, OP_COS   = 0xA0,
    OP_LOOP  = 0xB0, OP_ENDL  = 0xC0, OP_IF_GE = 0xD0, OP_ENDIF = 0xE0,
    OP_JUNK  = 0x05,
    OP_PRINT = 0xF1, OP_HALT  = 0xFF
};

struct CipherEngine {
    uint64_t state;

    CipherEngine(const std::string& password, uint64_t seed) {
        uint64_t hash = 0xCBF29CE484222325ULL;
        for (char c : password) {
            hash ^= static_cast<uint8_t>(c);
            hash *= 0x100000001B3ULL;
        }
        state = hash ^ seed;
    }

    uint8_t nextMask() {
        state = state * 6364136223846793005ULL + 1442695040888963407ULL;
        return static_cast<uint8_t>((state >> 32) & 0xFF);
    }

    uint64_t nextMask64() {
        state = state * 6364136223846793005ULL + 1442695040888963407ULL;
        return state;
    }
};

void writeNumber(std::vector<uint8_t>& bin, double val, CipherEngine& eng) {
    uint64_t raw;
    std::memcpy(&raw, &val, sizeof(double));
    uint64_t mask = eng.nextMask64();
    int rot = (mask & 63);
    uint64_t enc = std::rotl(raw, rot) ^ mask;
    for (int i = 0; i < 8; i++) {
        bin.push_back((enc >> (i * 8)) & 0xFF);
    }
}

double readNumber(const std::vector<uint8_t>& bin, size_t& ip, CipherEngine& eng) {
    uint64_t enc = 0;
    for (int i = 0; i < 8; i++) {
        enc |= (static_cast<uint64_t>(bin[ip++]) << (i * 8));
    }
    uint64_t mask = eng.nextMask64();
    int rot = (mask & 63);
    uint64_t raw = std::rotr(enc ^ mask, rot);
    double val;
    std::memcpy(&val, &raw, sizeof(double));
    return val;
}

void writeString(std::vector<uint8_t>& bin, const std::string& s, CipherEngine& eng) {
    uint8_t len = static_cast<uint8_t>(s.size());
    bin.push_back(len ^ eng.nextMask());
    for (char c : s) {
        bin.push_back(static_cast<uint8_t>(c) ^ eng.nextMask());
    }
}

std::string readString(const std::vector<uint8_t>& bin, size_t& ip, CipherEngine& eng) {
    uint8_t len = bin[ip++] ^ eng.nextMask();
    std::string s(len, '\0');
    for (size_t i = 0; i < len; i++) {
        s[i] = static_cast<char>(bin[ip++] ^ eng.nextMask());
    }
    return s;
}

std::vector<uint8_t> compileB20(const std::string& source, const std::string& password) {
    std::random_device rd;
    uint64_t seed = (static_cast<uint64_t>(rd()) << 32) | rd();
    CipherEngine eng(password, seed);

    std::vector<uint8_t> body;
    std::mt19937 rng(static_cast<uint32_t>(seed));

    auto emitOp = [&](Op op) {
        if ((rng() % 4) == 0) {
            body.push_back(static_cast<uint8_t>(OP_JUNK) ^ eng.nextMask());
            body.push_back(static_cast<uint8_t>(rng() & 0xFF));
        }
        body.push_back(static_cast<uint8_t>(op) ^ eng.nextMask());
    };

    auto emitVal = [&](const std::string& tok) {
        try {
            size_t idx;
            double num = std::stod(tok, &idx);
            if (idx == tok.size()) {
                emitOp(OP_CONST);
                writeNumber(body, num, eng);
                return;
            }
        } catch (...) {}
        emitOp(OP_LOAD);
        writeString(body, tok, eng);
    };

    std::istringstream stream(source);
    std::string line;
    while (std::getline(stream, line)) {
        size_t f = line.find_first_not_of(" \t");
        if (f == std::string::npos) continue;
        line = line.substr(f);
        if (line.substr(0, 2) == "--") continue;

        std::istringstream iss(line);
        std::string cmd;
        iss >> cmd;

        if (cmd == "let") {
            std::string name, eq, v1, op, v2;
            iss >> name >> eq >> v1;
            if (iss >> op >> v2) {
                emitVal(v1); emitVal(v2);
                if (op == "+") emitOp(OP_ADD);
                else if (op == "-") emitOp(OP_SUB);
                else if (op == "*") emitOp(OP_MUL);
                else if (op == "/") emitOp(OP_DIV);
            } else {
                emitVal(v1);
            }
            emitOp(OP_STORE);
            writeString(body, name, eng);
        } else if (cmd == "math") {
            std::string name, eq, fn, arg;
            iss >> name >> eq >> fn >> arg;
            emitVal(arg);
            if (fn == "sqrt") emitOp(OP_SQRT);
            else if (fn == "sin") emitOp(OP_SIN);
            else if (fn == "cos") emitOp(OP_COS);
            emitOp(OP_STORE);
            writeString(body, name, eng);
        } else if (cmd == "repeat") {
            double n; iss >> n;
            emitOp(OP_LOOP);
            writeNumber(body, n, eng);
        } else if (cmd == "end") {
            emitOp(OP_ENDL);
        } else if (cmd == "if_ge") {
            std::string v1, v2; iss >> v1 >> v2;
            emitVal(v1); emitVal(v2);
            emitOp(OP_IF_GE);
        } else if (cmd == "endif") {
            emitOp(OP_ENDIF);
        } else if (cmd == "print") {
            std::string name; iss >> name;
            emitVal(name);
            emitOp(OP_PRINT);
            writeString(body, name, eng);
        }
    }
    emitOp(OP_HALT);

    uint32_t checksum = 0x12345678;
    for (uint8_t b : body) checksum = std::rotl(checksum, 5) ^ b;

    std::vector<uint8_t> finalBin = {'B', '2', '0', 'X'};
    for (int i = 0; i < 8; i++) finalBin.push_back((seed >> (i * 8)) & 0xFF);
    for (int i = 0; i < 4; i++) finalBin.push_back((checksum >> (i * 8)) & 0xFF);
    finalBin.insert(finalBin.end(), body.begin(), body.end());
    return finalBin;
}

void runB20(const std::vector<uint8_t>& bin, const std::string& password) {
    if (bin.size() < 16 || bin[0] != 'B' || bin[1] != '2' || bin[2] != '0' || bin[3] != 'X') {
        std::cerr << "[Seguranca B-20] Formato invalido!\n";
        return;
    }

    uint64_t seed = 0;
    for (int i = 0; i < 8; i++) seed |= (static_cast<uint64_t>(bin[4 + i]) << (i * 8));

    uint32_t savedCheck = 0;
    for (int i = 0; i < 4; i++) savedCheck |= (static_cast<uint32_t>(bin[12 + i]) << (i * 8));

    uint32_t calcCheck = 0x12345678;
    for (size_t i = 16; i < bin.size(); i++) calcCheck = std::rotl(calcCheck, 5) ^ bin[i];

    if (savedCheck != calcCheck) {
        std::cerr << "[ALERTA ANTI-TAMPER] O arquivo .b20 foi modificado ou corrompido!\n";
        return;
    }

    CipherEngine eng(password, seed);
    double stack[64];
    int sp = 0;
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
            case OP_LOOP: {
                int c = static_cast<int>(readNumber(bin, ip, eng));
                loops.push_back({ip, c, eng.state});
                break;
            }
            case OP_ENDL: {
                if (--loops.back().count > 0) {
                    ip = loops.back().ip;
                    eng.state = loops.back().state;
                } else {
                    loops.pop_back();
                }
                break;
            }
            case OP_IF_GE: {
                double b = stack[--sp];
                double a = stack[--sp];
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
            case OP_PRINT: {
                std::string label = readString(bin, ip, eng);
                std::cout << "[B-20 PRO] " << label << " = " << stack[--sp] << "\n";
                break;
            }
            case OP_HALT: return;
            default:
                std::cerr << "[Erro B-20] Senha incorreta ou sinal corrompido!\n";
                return;
        }
    }
}

int main(int argc, char* argv[]) {
    if (argc < 4) {
        std::cout << "Uso:\n"
                  << "  ./b20 build entrada.b saida.b20 SUA_SENHA\n"
                  << "  ./b20 run saida.b20 SUA_SENHA\n";
        return 1;
    }

    std::string mode = argv[1];
    if (mode == "build") {
        std::ifstream in(argv[2]);
        std::stringstream buf; buf << in.rdbuf();
        auto bin = compileB20(buf.str(), argv[4]);

        std::ofstream out(argv[3], std::ios::binary); out.write(reinterpret_cast<const char*>(bin.data()), bin.size());
std::cout << "[B-20 PRO] Compilado com Criptografia Polimorfica (" << bin.size() << " bytes)\n";
} else if (mode == "run") {
std::ifstream in(argv[2], std::ios::binary);
std::vector<uint8_t> bin((std::istreambuf_iterator(in)), std::istreambuf_iterator());
auto t1 = std::chrono::high_resolution_clock::now();
runB20(bin, argv[3]);
auto t2 = std::chrono::high_resolution_clock::now();
auto us = std::chrono::duration_caststd::chrono::microseconds(t2 - t1).count();
std::cout << "Velocidade B-20 PRO: " << us << " us\n";
}
return 0;
}
