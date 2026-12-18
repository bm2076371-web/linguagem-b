#pragma once
#include <string>
#include <sstream>
#include <unordered_set>

inline std::string transpileBPP(const std::string& source) {
    std::stringstream out;
    out << "#include <cstdio>\n#include <cmath>\n#include <chrono>\n#include <cstdlib>\n\n";
    out << "inline double clamp_val(double v, double lo, double hi) { return v < lo ? lo : (v > hi ? hi : v); }\n\n";
    out << "int main() {\n";
    out << "    long long max_rt_us = 1000000;\n";
    out << "    auto t1 = std::chrono::high_resolution_clock::now();\n";

    std::unordered_set<std::string> declared;
    std::istringstream stream(source);
    std::string line;
    int lineNum = 0;

    while (std::getline(stream, line)) {
        lineNum++;
        size_t f = line.find_first_not_of(" \t");
        if (f == std::string::npos) continue;
        line = line.substr(f);
        if (line.substr(0, 2) == "--") continue;

        std::istringstream iss(line);
        std::string cmd; iss >> cmd;

        if (cmd == "@realtime") {
            long long limit; iss >> limit;
            out << "    max_rt_us = " << limit << ";\n";
        } else if (cmd == "require") {
            std::string cond; std::getline(iss, cond);
            out << "    if (!(" << cond << ")) { std::printf(\"[B++ ABORT] Falha de Pre-Condicao (Linha " << lineNum << "):" << cond << "\\n\"); return 2; }\n";
        } else if (cmd == "ensure") {
            std::string cond; std::getline(iss, cond);
            out << "    if (!(" << cond << ")) { std::printf(\"[B++ ABORT] Falha de Pos-Condicao (Linha " << lineNum << "):" << cond << "\\n\"); return 3; }\n";
        } else if (cmd == "let") {
            std::string name, eq, rest; iss >> name >> eq; std::getline(iss, rest);
            if (declared.find(name) == declared.end()) {
                out << "    double " << name << " =" << rest << ";\n";
                declared.insert(name);
            } else {
                out << "    " << name << " =" << rest << ";\n";
            }
            out << "    if (std::isnan(" << name << ") || std::isinf(" << name << ")) { std::printf(\"[B++ FAULT] Erro matematico NaN/Inf em '" << name << "'!\\n\"); return 4; }\n";
        } else if (cmd == "repeat") {
            std::string n; iss >> n;
            out << "    for (long long _i = 0; _i < " << n << "; ++_i) {\n";
        } else if (cmd == "end") {
            out << "    }\n";
        } else if (cmd == "if") {
            std::string cond; std::getline(iss, cond);
            out << "    if (" << cond << ") {\n";
        } else if (cmd == "else") {
            out << "    } else {\n";
        } else if (cmd == "endif") {
            out << "    }\n";
        } else if (cmd == "break") {
            out << "    break;\n";
        } else if (cmd == "print") {
            std::string name; iss >> name;
            out << "    std::printf(\"[B++ AVIONICS] " << name << " = %.4f\\n\", " << name << ");\n";
        }
    }

    out << "    auto t2 = std::chrono::high_resolution_clock::now();\n";
    out << "    auto us = std::chrono::duration_cast<std::chrono::microseconds>(t2 - t1).count();\n";
    out << "    if (us > max_rt_us) { std::printf(\"[B++ REALTIME VIOLATION] Excedeu %lld us (levou %lld us)!\\n\", max_rt_us, us); return 5; }\n";
    out << "    std::printf(\"[B++ OK] Tempo Real Verificado: %lld us (Limite: %lld us)\\n\", us, max_rt_us);\n";
    out << "    return 0;\n}\n";
    return out.str();
}
