#pragma once
#include <vector>
#include <string>
#include <cstdint>
#include <cstring>
#include <bit>

enum Op : uint8_t {
    OP_CONST = 0x10, OP_LOAD  = 0x20, OP_STORE = 0x30,
    OP_ADD   = 0x40, OP_SUB   = 0x50, OP_MUL   = 0x60, OP_DIV   = 0x70,
    OP_SQRT  = 0x80, OP_SIN   = 0x90, OP_COS   = 0xA0,
    OP_LOOP  = 0xB0, OP_ENDL  = 0xC0, OP_IF_GE = 0xD0, OP_ENDIF = 0xE0,
    OP_JUNK  = 0x05, OP_PRINT = 0xF1, OP_HALT  = 0xFF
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

inline void writeNumber(std::vector<uint8_t>& bin, double val, CipherEngine& eng) {
    uint64_t raw; std::memcpy(&raw, &val, sizeof(double));
    uint64_t mask = eng.nextMask64();
    uint64_t enc = std::rotl(raw, mask & 63) ^ mask;
    for (int i = 0; i < 8; i++) bin.push_back((enc >> (i * 8)) & 0xFF);
}

inline double readNumber(const std::vector<uint8_t>& bin, size_t& ip, CipherEngine& eng) {
    uint64_t enc = 0;
    for (int i = 0; i < 8; i++) enc |= (static_cast<uint64_t>(bin[ip++]) << (i * 8));
    uint64_t mask = eng.nextMask64();
    uint64_t raw = std::rotr(enc ^ mask, mask & 63);
    double val; std::memcpy(&val, &raw, sizeof(double));
    return val;
}

inline void writeString(std::vector<uint8_t>& bin, const std::string& s, CipherEngine& eng) {
    bin.push_back(static_cast<uint8_t>(s.size()) ^ eng.nextMask());
    for (char c : s) bin.push_back(static_cast<uint8_t>(c) ^ eng.nextMask());
}

inline std::string readString(const std::vector<uint8_t>& bin, size_t& ip, CipherEngine& eng) {
    uint8_t len = bin[ip++] ^ eng.nextMask();
    std::string s(len, '\0');
    for (size_t i = 0; i < len; i++) s[i] = static_cast<char>(bin[ip++] ^ eng.nextMask());
    return s;
}
