#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <unordered_map>
#include <cmath>
#include <chrono>
#include <cctype>

struct Parser {
    std::string text;
    size_t pos = 0;
    std::unordered_map<std::string, double>& vars;

    Parser(const std::string& t, std::unordered_map<std::string, double>& v) : text(t), vars(v) {}

    void skipSpaces() {
        while (pos < text.size() && std::isspace(text[pos])) pos++;
    }

    double parseExpression() {
        double left = parseTerm();
        while (true) {
            skipSpaces();
            if (pos < text.size() && (text[pos] == '+' || text[pos] == '-')) {
                char op = text[pos++];
                double right = parseTerm();
                left = (op == '+') ? (left + right) : (left - right);
            } else break;
        }
        return left;
    }

    double parseTerm() {
        double left = parsePower();
        while (true) {
            skipSpaces();
            if (pos < text.size() && (text[pos] == '*' || text[pos] == '/')) {
                char op = text[pos++];
                double right = parsePower();
                if (op == '/' && right == 0.0) {
                    std::cerr << "[Erro B-19] Divisao por zero!\n";
                    exit(1);
                }
                left = (op == '*') ? (left * right) : (left / right);
            } else break;
        }
        return left;
    }

    double parsePower() {
        double left = parseFactor();
        skipSpaces();
        if (pos < text.size() && text[pos] == '^') {
            pos++;
            double right = parsePower();
            return std::pow(left, right);
        }
        return left;
    }

    double parseFactor() {
        skipSpaces();
        if (pos < text.size() && text[pos] == '-') {
            pos++;
            return -parseFactor();
        }
        if (pos < text.size() && text[pos] == '(') {
            pos++;
            double val = parseExpression();
            skipSpaces();
            if (pos < text.size() && text[pos] == ')') pos++;
            return val;
        }
        if (pos < text.size() && (std::isdigit(text[pos]) || text[pos] == '.')) {
            size_t start = pos;
            while (pos < text.size() && (std::isdigit(text[pos]) || text[pos] == '.')) pos++;
            return std::stod(text.substr(start, pos - start));
        }
        if (pos < text.size() && (std::isalpha(text[pos]) || text[pos] == '_')) {
            size_t start = pos;
            while (pos < text.size() && (std::isalnum(text[pos]) || text[pos] == '_')) pos++;
            std::string id = text.substr(start, pos - start);
            skipSpaces();
            if (pos < text.size() && text[pos] == '(') {
                pos++;
                double arg = parseExpression();
                skipSpaces();
                if (pos < text.size() && text[pos] == ')') pos++;
                if (id == "sin") return std::sin(arg);
                if (id == "cos") return std::cos(arg);
                if (id == "sqrt") return std::sqrt(arg);
                if (id == "abs") return std::abs(arg);
                if (id == "clamp") return (arg < 0.0) ? 0.0 : (arg > 1.0 ? 1.0 : arg);
                std::cerr << "[Erro B-19] Funcao matematica desconhecida: " << id << "\n";
                exit(1);
            }
            if (id == "PI") return 3.14159265358979323846;
            return vars[id];
        }
        return 0.0;
    }
};

bool evalCondition(const std::string& cond, std::unordered_map<std::string, double>& vars) {
    std::vector<std::string> ops = {"==", "!=", ">=", "<=", ">", "<"};
    for (const auto& op : ops) {
        size_t idx = cond.find(op);
        if (idx != std::string::npos) {
            Parser pLeft(cond.substr(0, idx), vars);
            Parser pRight(cond.substr(idx + op.size()), vars);
            double l = pLeft.parseExpression();
            double r = pRight.parseExpression();
            if (op == "==") return l == r;
            if (op == "!=") return l != r;
            if (op == ">=") return l >= r;
            if (op == "<=") return l <= r;
            if (op == ">")  return l > r;
            if (op == "<")  return l < r;
        }
    }
    return false;
}

int main(int argc, char* argv[]) {
    if (argc < 2) { std::cout << "Uso: ./b19 arquivo.b\n"; return 1; }
    std::ifstream file(argv[1]);
    if (!file) { std::cerr << "Erro ao abrir arquivo.\n"; return 1; }

    std::vector<std::string> lines;
    std::string line;
    while (std::getline(file, line)) lines.push_back(line);

    auto t1 = std::chrono::high_resolution_clock::now();
    std::unordered_map<std::string, double> vars;

    struct LoopFrame { size_t lineIdx; int remaining; };
    std::vector<LoopFrame> loops;

    for (size_t i = 0; i < lines.size(); i++) {
        std::string l = lines[i];
        size_t first = l.find_first_not_of(" \t");
        if (first == std::string::npos) continue;
        l = l.substr(first);
        if (l.substr(0, 2) == "--") continue;

        if (l.rfind("let ", 0) == 0) {
            size_t eq = l.find('=');
            std::string name = l.substr(4, eq - 4);
            name.erase(0, name.find_first_not_of(" \t"));
            name.erase(name.find_last_not_of(" \t") + 1);
            Parser p(l.substr(eq + 1), vars);
            vars[name] = p.parseExpression();
        } else if (l.rfind("print ", 0) == 0) {
            std::string expr = l.substr(6);
            expr.erase(0, expr.find_first_not_of(" \t"));
            expr.erase(expr.find_last_not_of(" \t") + 1);
            Parser p(expr, vars);
            std::cout << "[B-19] " << expr << " = " << p.parseExpression() << "\n";
        } else if (l.rfind("repeat ", 0) == 0) {
            Parser p(l.substr(7), vars);
            int count = static_cast<int>(p.parseExpression());
            loops.push_back({i, count});
        } else if (l == "end") {
            if (!loops.empty()) {
                if (--loops.back().remaining > 0) {
                    i = loops.back().lineIdx;
                } else {
                    loops.pop_back();
                }
            }
        } else if (l.rfind("if ", 0) == 0) {
            size_t thenPos = l.find(" then");
            std::string cond = l.substr(3, thenPos - 3);
            if (!evalCondition(cond, vars)) {
                int depth = 1;
                while (++i < lines.size() && depth > 0) {
                    std::string sub = lines[i];
                    size_t f = sub.find_first_not_of(" \t");
                    if (f == std::string::npos) continue;
                    sub = sub.substr(f);
                    if (sub.rfind("if ", 0) == 0) depth++;
                    else if (sub == "endif") depth--;
                }
            }
        } else if (l == "endif") {
            // Fim do bloco if
        } else {
            std::cerr << "[Erro B-19] Linha " << (i + 1) << ": sintaxe desconhecida -> " << l << "\n";
            return 1;
        }
    }

    auto t2 = std::chrono::high_resolution_clock::now();
    auto us = std::chrono::duration_cast<std::chrono::microseconds>(t2 - t1).count();
    std::cout << "Tempo total B-19: " << us << " us\n";
    return 0;
}
