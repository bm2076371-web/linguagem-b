#pragma once
#include <string>
#include <sstream>
#include <unordered_set>

inline std::string transpileToNative(const std::string& source) {
    std::stringstream out;
    out << "#include <cstdio>\n#include <cmath>\n#include <chrono>\n\n";
    out << "int main() {\n";
    out << "    auto t1 = std::chrono::high_resolution_clock::now();\n";

    std::unordered_set<std::string> declared;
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
            std::string name, eq, rest;
            iss >> name >> eq;
            std::getline(iss, rest);
            if (declared.find(name) == declared.end()) {
                out << "    double " << name << " =" << rest << ";\n";
                declared.insert(name);
            } else {
                out << "    " << name << " =" << rest << ";\n";
            }
        } else if (cmd == "math") {
            std::string name, eq, fn, arg;
            iss >> name >> eq >> fn >> arg;
            if (declared.find(name) == declared.end()) {
                out << "    double " << name << " = std::" << fn << "(" << arg << ");\n";
                declared.insert(name);
            } else {
                out << "    " << name << " = std::" << fn << "(" << arg << ");\n";
            }
        } else if (cmd == "repeat") {
            std::string n; iss >> n;
            out << "    for (long long _i = 0; _i < " << n << "; ++_i) {\n";
        } else if (cmd == "end") {
            out << "    }\n";
        } else if (cmd == "if_ge") {
            std::string v1, v2; iss >> v1 >> v2;
            out << "    if (" << v1 << " >= " << v2 << ") {\n";
        } else if (cmd == "endif") {
            out << "    }\n";
        } else if (cmd == "print") {
            std::string name; iss >> name;
            out << "    std::printf(\"[B+ ARM64] " << name << " = %.6g\\n\", " << name << ");\n";
        }
    }

    out << "    auto t2 = std::chrono::high_resolution_clock::now();\n";
    out << "    auto ns = std::chrono::duration_cast<std::chrono::nanoseconds>(t2 - t1).count();\n";
    out << "    std::printf(\"Velocidade B+ Nativo: %lld ns (%.3f us)\\n\", ns, ns / 1000.0);\n";
    out << "    return 0;\n}\n";
    return out.str();
}
