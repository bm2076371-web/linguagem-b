#include "bsig.hpp"
#include <iostream>
#include <string>
#include <cstdlib>
#include <cstdio>

int main(int argc, char* argv[]) {
    if (argc < 3) {
        std::cout << "=== LINGUAGEM B (Toolchain Global) ===\n"
                  << "  b 19 arquivo.b                  -> Executa na VM B-19\n"
                  << "  b 20-lock in.b out.b20 SENHA    -> Criptografa B-20 PRO\n"
                  << "  b 20-run out.b20 SENHA          -> Executa binario B-20 PRO\n"
                  << "  b plus in.b saida_arm64         -> Compila nativo B+ (Top 1 Velocidade)\n"
                  << "  b pp in.bpp saida_voo           -> Compila aeroespacial B++ (Tempo Real)\n"
                  << "  b sig-lock in.b out.bsig CHAVE  -> Traduz para Sinais Alienigenas (.bsig)\n"
                  << "  b sig-run in.bsig CHAVE         -> Decodifica sinais e roda no B+\n";
        return 1;
    }

    std::string mode = argv[1];
    std::string cmd;

    if (mode == "19") {
        cmd = "b19 " + std::string(argv[2]);
    } else if (mode == "20-lock" && argc >= 5) {
        cmd = "b20 build " + std::string(argv[2]) + " " + std::string(argv[3]) + " " + std::string(argv[4]);
    } else if (mode == "20-run" && argc >= 4) {
        cmd = "b20 run " + std::string(argv[2]) + " " + std::string(argv[3]);
    } else if (mode == "plus" && argc >= 4) {
        cmd = "bplus " + std::string(argv[2]) + " " + std::string(argv[3]);
    } else if (mode == "pp2") { cmd = "bpp2 " + std::string(argv[2]) + " " + std::string(argv[3]); } else if (mode == "pp" && argc >= 4) {
        cmd = "bpp " + std::string(argv[2]) + " " + std::string(argv[3]);
    } else if (mode == "sig-lock" && argc >= 5) {
        uint8_t key = static_cast<uint8_t>(std::hash<std::string>{}(argv[4]) & 0xFF);
        encodeToSignals(argv[2], argv[3], key);
        std::cout << "[B-SIG] Codigo traduzido para sinais criptografados -> " << argv[3] << "\n";
        return 0;
    } else if (mode == "sig-run" && argc >= 4) {
        uint8_t key = static_cast<uint8_t>(std::hash<std::string>{}(argv[3]) & 0xFF);
        std::string code = decodeFromSignals(argv[2], key);
        std::ofstream tmp(".bsig_tmp.b"); tmp << code; tmp.close();
        int r = std::system("bplus .bsig_tmp.b .bsig_exec && ./.bsig_exec");
        std::remove(".bsig_tmp.b"); std::remove(".bsig_exec");
        return r;
    } else {
        std::cerr << "[Erro B] Argumentos invalidos.\n";
        return 1;
    }

    return std::system(cmd.c_str());
}
