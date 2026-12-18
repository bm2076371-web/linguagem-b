#include "bplus_gen.hpp"
#include <iostream>
#include <fstream>
#include <cstdlib>

int main(int argc, char* argv[]) {
    if (argc < 3) {
        std::cout << "Uso: ./bplus arquivo.b programa_nativo\n";
        return 1;
    }

    std::ifstream in(argv[1]);
    if (!in) { std::cerr << "Erro ao abrir " << argv[1] << "\n"; return 1; }

    std::stringstream buf;
    buf << in.rdbuf();

    std::string nativeCode = transpileToNative(buf.str());
    std::ofstream tmp(".bplus_stage.cpp");
    tmp << nativeCode;
    tmp.close();

    std::string cmd = "clang++ -O3 -march=native -ffast-math -std=c++20 .bplus_stage.cpp -o " + std::string(argv[2]);
    int res = std::system(cmd.c_str());
    std::remove(".bplus_stage.cpp");

    if (res == 0) {
        std::cout << "[B+] Compilado para codigo de maquina ARM64 -> ./" << argv[2] << "\n";
    } else {
        std::cerr << "[Erro B+] Falha na geracao nativa.\n";
    }
    return res;
}
