#include "bpp2_gen.hpp"
#include <iostream>
#include <fstream>
#include <cstdlib>

int main(int argc, char* argv[]) {
    if (argc < 3) { std::cout << "Uso: b pp2 missao.bpp2 executavel\n"; return 1; }
    std::ifstream in(argv[1]);
    if (!in) { std::cerr << "Erro ao abrir " << argv[1] << "\n"; return 1; }
    std::stringstream buf; buf << in.rdbuf();

    std::ofstream tmp(".bpp2_flight.cpp");
    tmp << transpileBPP2(buf.str());
    tmp.close();

    // Otimizacao maxima ARM64: LTO, Loop Unrolling, FMA e NEON SIMD
    std::string cmd = "clang++ -O3 -mcpu=native -flto -funroll-loops -ffp-contract=fast -fno-math-errno -std=c++20 .bpp2_flight.cpp -o " + std::string(argv[2]);
    int res = std::system(cmd.c_str());
    std::remove(".bpp2_flight.cpp");
    if (res == 0) std::cout << "[B++2-TURBO] Binario ARM64 Ultra-Otimizado -> ./" << argv[2] << "\n";
    return res;
}
