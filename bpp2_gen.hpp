#pragma once
#include <string>
#include <sstream>
#include <unordered_set>
#include <vector>

inline std::string transpileBPP2(const std::string& source) {
    std::unordered_set<std::string> numVars, vecVars;
    std::vector<std::string> lines, topDefs;
    std::istringstream scan(source);
    std::string rawLine;
    bool inFuncOrStruct = false;

    while (std::getline(scan, rawLine)) {
        size_t f = rawLine.find_first_not_of(" \t\r\n");
        std::string l = (f == std::string::npos) ? "" : rawLine.substr(f);

        if (l.rfind("fn ", 0) == 0 || l.rfind("struct ", 0) == 0) {
            inFuncOrStruct = true;
            if (l.rfind("fn ", 0) == 0) {
                size_t p1 = l.find('('), p2 = l.find(')'), arrow = l.find("->"), brace = l.find('{');
                std::string fname = l.substr(3, p1 - 3);
                std::string rawArgs = l.substr(p1 + 1, p2 - p1 - 1);
                std::string args, tok; std::stringstream ss(rawArgs);
                while (std::getline(ss, tok, ',')) {
                    size_t a = tok.find_first_not_of(" ");
                    if (a != std::string::npos) {
                        if (!args.empty()) args += ", ";
                        args += "double " + tok.substr(a);
                    }
                }
                std::string ret = (arrow != std::string::npos) ? l.substr(arrow + 2, brace - (arrow + 2)) : "void";
                topDefs.push_back(ret + " " + fname + "(" + args + ") {");
            } else {
                topDefs.push_back(l);
            }
            continue;
        }
        if (inFuncOrStruct) {
            topDefs.push_back(rawLine);
            if (l == "}" || l == "};") inFuncOrStruct = false;
            continue;
        }

        lines.push_back(rawLine);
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
    out << "#include \"aero_math.hpp\"\n#include \"hardware_io.hpp\"\n\n";
    for (const auto& d : topDefs) out << d << "\n";

    out << "\nint main() {\n";
    out << "    long long max_rt_us = 1000000; bool turbo_mode = false;\n";
    out << "    static char bb_buf[65536]; FILE* blackbox = nullptr;\n";
    out << "    FlightBus bus;\n";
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

        if (cmd == "@turbo") {
            out << "    turbo_mode = true;\n";
        } else if (cmd == "@realtime") {
            long long limit; iss >> limit; out << "    max_rt_us = " << limit << ";\n";
        } else if (cmd == "@cpp") {
            std::string rawCpp; std::getline(iss, rawCpp); out << "    " << rawCpp << "\n";
        } else if (cmd == "connect_sensor") {
            std::string port; iss >> port;
            out << "    bool hw_ok = bus.connect(\"" << port << "\");\n";
            out << "    std::printf(\"[B++2 BUS] Porta %s -> %s\\n\", \"" << port << "\", hw_ok ? \"CONECTADA\" : \"MODO BANCADA HIL\");\n";
        } else if (cmd == "servo_pwm") {
            std::string ch, val; iss >> ch >> val; out << "    bus.send_actuator(" << ch << ", " << val << ");\n";
        } else if (cmd == "blackbox") {
            std::string fname; iss >> fname;
            out << "    blackbox = std::fopen(\"" << fname << "\", \"w\");\n";
            out << "    if (blackbox) { std::setvbuf(blackbox, bb_buf, _IOFBF, sizeof(bb_buf)); std::fprintf(blackbox, \"step,val1,val2,val3\\n\"); }\n";
        } else if (cmd == "log") {
            std::string a, b, c; iss >> a >> b >> c;
            out << "    if (blackbox) std::fprintf(blackbox, \"%lld,%.4f,%.4f,%.4f\\n\", _i, " << a << ", " << b << ", " << c << ");\n";
        } else if (cmd == "require") {
            std::string cond; std::getline(iss, cond);
            out << "    if (!(" << cond << ")) { std::printf(\"[B++2 ABORT] Pre-Condicao Linha " << lineNum << "\\n\"); return 2; }\n";
        } else if (cmd == "ensure") {
            std::string cond; std::getline(iss, cond);
            out << "    if (!(" << cond << ")) { auto t_err = std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::high_resolution_clock::now() - t1).count(); std::printf(\"[B++2 ABORT] Pos-Condicao Linha " << lineNum << " | Tempo: %lld ns (%.3f ms)\\n\", t_err, t_err / 1000000.0); return 3; }\n";
        } else if (cmd == "let") {
            std::string name, eq, rest; iss >> name >> eq; std::getline(iss, rest);
            out << "    " << name << " =" << rest << ";\n";
            out << "    if (!turbo_mode && (std::isnan(" << name << ") || std::isinf(" << name << "))) { std::printf(\"[B++2 FAULT] NaN/Inf em '" << name << "'\\n\"); return 4; }\n";
        } else if (cmd == "vec3") {
            std::string name, eq, rest; iss >> name >> eq; std::getline(iss, rest); out << "    " << name << " =" << rest << ";\n";
        } else if (cmd == "repeat") {
            std::string n; iss >> n; out << "    for (long long _i = 0; _i < " << n << "; ++_i) {\n";
        } else if (cmd == "end") { out << "    }\n";
        } else if (cmd == "if") { std::string cond; std::getline(iss, cond); out << "    if (" << cond << ") {\n";
        } else if (cmd == "else") { out << "    } else {\n";
        } else if (cmd == "endif") { out << "    }\n";
        } else if (cmd == "break") { out << "    break;\n";
        } else if (cmd == "print") {
            std::string name; iss >> name; out << "    std::printf(\"[B++2 FLIGHT] " << name << " = %.4f\\n\", " << name << ");\n";
        } else if (cmd == "print_vec") {
            std::string name; iss >> name;
            out << "    std::printf(\"[B++2 VEC3] " << name << " = (%.2f, %.2f, %.2f) |mag=%.2f|\\n\", " << name << ".x, " << name << ".y, " << name << ".z, vmag(" << name << "));\n";
        }
    }

    out << "    if (blackbox) std::fclose(blackbox);\n";
    out << "    auto t2 = std::chrono::high_resolution_clock::now();\n";
    out << "    auto ns = std::chrono::duration_cast<std::chrono::nanoseconds>(t2 - t1).count();\n";
    out << "    long long us = ns / 1000; double ms = ns / 1000000.0;\n";
    out << "    if (us > max_rt_us) { std::printf(\"[B++2 REALTIME VIOLATION] %lld ns | %lld us | %.3f ms\\n\", ns, us, ms); return 5; }\n";
    out << "    std::printf(\"[B++2 OK] Tempo Real: %lld ns | %lld us | %.3f ms (Limite: %lld us)\\n\", ns, us, ms, max_rt_us);\n";
    out << "    return 0;\n}\n";
    return out.str();
}
