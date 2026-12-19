#!/data/data/com.termux/files/usr/bin/bash
echo "=== Instalando Linguagem B (Toolchain Oficial) ==="
clang++ -O3 -std=c++20 b19.cpp -o b19
clang++ -O3 -std=c++20 main.cpp -o b20
clang++ -O3 -std=c++20 bplus.cpp -o bplus
clang++ -O3 -std=c++20 bpp.cpp -o bpp
clang++ -O3 -std=c++20 bpp2.cpp -o bpp2
clang++ -O3 -std=c++20 b_cli.cpp -o b

DEST="${PREFIX:-/usr/local}/bin"
cp b b19 b20 bplus bpp bpp2 "$DEST/"
cp aero_math.hpp hardware_io.hpp "${PREFIX:-/usr/local}/include/"
echo "[OK] Linguagem B instalada com sucesso! Digite 'b' para comecar."
