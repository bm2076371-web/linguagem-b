#pragma once
#include <string>
#include <sstream>
#include <unordered_set>
#include <vector>

inline std::string transpileBPP2(const std::string& source) {
    std::unordered_set<std::string> numVars, vecVars;
    std::vector<std::string> lines;
    std::istringstream scan(source);
    std::string rawLine;

    while (std::getline(scan, rawLine)) {
        lines.push_back(rawLine);
        size_t f = rawLine.find_first_not_of(" \t\r\n");
        if (f == std::string::npos) continue;
        std::string l = rawLine.substr(f);
        if (l.rfind("let ", 0) == 0) {
            std::istringstream iss(l);
            std::string cmd, name; iss >> cmd >> name;
            if (!name.empty()) numVars.insert(name);
        } else if (l.rfind("vec3 ", 0) == 0) {
            std::istringstream iss(l);
            std::string cmd, name; iss >> cmd >> name;
            if (!name.empty()) vecVars.insert(name);
        }
    }

    std::stringstream out;
    out << "#include <cstdio>\n#include <chrono>\n#include <cstdlib>\n";
    out << "#include \"aero_math.hpp\"\n\n";
    out << "int main() {\n";
    out << "    long long max_rt_us = 1000000;\n";
    out << "    FILE* blackbox = nullptr;\n";
    for (const auto& v : numVars) out << "    double " << v << " = 0.0;\n";
    for (const auto& v : vecVars) out << "    Vec3 " << v << " = {0.0, 0.0, 0.0};\n";
    out << "    auto t1 = std::chrono::high_resolution_clock::now();\n";

    int lineNum = 0;
    for (const auto& raw : lines) {
        lineNum++;
        size_t f = raw.find_first_not_of(" \t\r\n");
        if (f == std::string::npos) continue;
        std::string line = raw.substr(f);
        if (line.substr(0, 2) == "--") continue;

        std::istringstream iss(line);
        std::string cmd; iss >> cmd;

        if (cmd == "@realtime") {
            long long limit; iss >> limit; out << "    max_rt_us = " << limit << ";\n";
        } else if (cmd == "blackbox") {
            std::string fname; iss >> fname;
            out << "    blackbox = std::fopen(\"" << fname << "\", \"w\");\n";
            out << "    if (blackbox) std::fprintf(blackbox, \"step,val1,val2,val3\\n\");\n";
        } else if (cmd == "log") {
            std::string a, b, c; iss >> a >> b >> c;
            out << "    if (blackbox) std::fprintf(blackbox, \"%lld,%.4f,%.4f,%.4f\\n\", _i, " << a << ", " << b << ", " << c << ");\n";
        } else if (cmd == "require") {
            std::string cond; std::getline(iss, cond);
            out << "    if (!(" << cond << ")) { std::printf(\"[B++2 ABORT] Pre-Condicao Linha " << lineNum << "\\n\"); return 2; }\n";
        } else if (cmd == "ensure") {
            std::string cond; std::getline(iss, cond);
            out << "    if (!(" << cond << ")) { std::printf(\"[B++2 ABORT] Pos-Condicao Linha " << lineNum << "\\n\"); return 3; }\n";
        } else if (cmd == "let") {
            std::string name, eq, rest; iss >> name >> eq; std::getline(iss, rest);
            out << "    " << name << " =" << rest << ";\n";
            out << "    if (std::isnan(" << name << ") || std::isinf(" << name << ")) { std::printf(\"[B++2 FAULT] NaN/Inf em '" << name << "'\\n\"); return 4; }\n";
        } else if (cmd == "vec3") {
            std::string name, eq, rest; iss >> name >> eq; std::getline(iss, rest);
            out << "    " << name << " =" << rest << ";\n";
        } else if (cmd == "repeat") {
            std::string n; iss >> n; out << "    for (long long _i = 0; _i < " << n << "; ++_i) {\n";
        } else if (cmd == "end") { out << "    }\n";
        } else if (cmd == "if") { std::string cond; std::getline(iss, cond); out << "    if (" << cond << ") {\n";
        } else if (cmd == "else") { out << "    } else {\n";
        } else if (cmd == "endif") { out << "    }\n";
        } else if (cmd == "break") { out << "    break;\n";
        } else if (cmd == "print") {
            std::string name; iss >> name;
            out << "    std::printf(\"[B++2 FLIGHT] " << name << " = %.4f\\n\", " << name << ");\n";
        } else if (cmd == "print_vec") {
            std::string name; iss >> name;
            out << "    std::printf(\"[B++2 VEC3] " << name << " = (%.2f, %.2f, %.2f) |mag=%.2f|\\n\", " << name << ".x, " << name << ".y, " << name << ".z, vmag(" << name << "));\n";
        }
    }

    out << "    if (blackbox) std::fclose(blackbox);\n";
    out << "    auto t2 = std::chrono::high_resolution_clock::now();\n";
    out << "    auto us = std::chrono::duration_cast<std::chrono::microseconds>(t2 - t1).count();\n";
    out << "    if (us > max_rt_us) { std::printf(\"[B++2 REALTIME VIOLATION] Excedeu %lld us!\\n\", max_rt_us); return 5; }\n";
    out << "    std::printf(\"[B++2 OK] Missao Concluida em %lld us (Limite: %lld us)\\n\", us, max_rt_us);\n";
    out << "    return 0;\n}\n";
    return out.str();
}
