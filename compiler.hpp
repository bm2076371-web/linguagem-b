#pragma once
#include "cipher.hpp"
#include <sstream>
#include <random>

inline std::vector<uint8_t> compileB20(const std::string& source, const std::string& password) {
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
            size_t idx; double num = std::stod(tok, &idx);
            if (idx == tok.size()) { emitOp(OP_CONST); writeNumber(body, num, eng); return; }
        } catch (...) {}
        emitOp(OP_LOAD); writeString(body, tok, eng);
    };

    std::istringstream stream(source);
    std::string line;
    while (std::getline(stream, line)) {
        size_t f = line.find_first_not_of(" \t");
        if (f == std::string::npos) continue;
        line = line.substr(f);
        if (line.substr(0, 2) == "--") continue;
        std::istringstream iss(line);
        std::string cmd; iss >> cmd;

        if (cmd == "let") {
            std::string name, eq, v1, op, v2; iss >> name >> eq >> v1;
            if (iss >> op >> v2) {
                emitVal(v1); emitVal(v2);
                if (op == "+") emitOp(OP_ADD);
                else if (op == "-") emitOp(OP_SUB);
                else if (op == "*") emitOp(OP_MUL);
                else if (op == "/") emitOp(OP_DIV);
            } else emitVal(v1);
            emitOp(OP_STORE); writeString(body, name, eng);
        } else if (cmd == "math") {
            std::string name, eq, fn, arg; iss >> name >> eq >> fn >> arg;
            emitVal(arg);
            if (fn == "sqrt") emitOp(OP_SQRT);
            else if (fn == "sin") emitOp(OP_SIN);
            else if (fn == "cos") emitOp(OP_COS);
            emitOp(OP_STORE); writeString(body, name, eng);
        } else if (cmd == "repeat") {
            double n; iss >> n; emitOp(OP_LOOP); writeNumber(body, n, eng);
        } else if (cmd == "end") emitOp(OP_ENDL);
        else if (cmd == "if_ge") {
            std::string v1, v2; iss >> v1 >> v2; emitVal(v1); emitVal(v2); emitOp(OP_IF_GE);
        } else if (cmd == "endif") emitOp(OP_ENDIF);
        else if (cmd == "print") {
            std::string name; iss >> name; emitVal(name); emitOp(OP_PRINT); writeString(body, name, eng);
        }
    }
    emitOp(OP_HALT);

    uint32_t check = 0x12345678;
    for (uint8_t b : body) check = std::rotl(check, 5) ^ b;

    std::vector<uint8_t> out = {'B', '2', '0', 'X'};
    for (int i = 0; i < 8; i++) out.push_back((seed >> (i * 8)) & 0xFF);
    for (int i = 0; i < 4; i++) out.push_back((check >> (i * 8)) & 0xFF);
    out.insert(out.end(), body.begin(), body.end());
    return out;
}
