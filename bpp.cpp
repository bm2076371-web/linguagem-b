#include "bpp_gen.hpp"
#include <iostream>
#include <fstream>
#include <cstdlib>

int main(int argc, char* argv[]) {
    if (argc < 3) {
        std::cout << "Uso: ./bpp programa.bpp executavel_voo\n";
        return 1;
    }

    std::ifstream in(argv[1]);
    if (!in) { std::cerr << "Erro ao abrir " << argv[1] << "\n"; return 1; }

    std::stringstream buf;
    buf << in.rdbuf();

    std::string code = transpileBPP(buf.str());
    std::ofstream tmp(".bpp_flight.cpp");
    tmp << code;
    tmp.close();

    // Compila com C++20 sem fast-math para manter precisao rigorosa IEEE-754 (zero erro de arredondamento)
    std::string cmd = "clang++ -O3 -march=native -std=c++20 .bpp_flight.cpp -o " + std::string(argv[2]);
    int res = std::system(cmd.c_str());
    std::remove(".bpp_flight.cpp");

    if (res == 0) {
        std::cout << "[B++] Binario de Missao Critica gerado -> ./" << argv[2] << "\n";
    }
    return res;
}
