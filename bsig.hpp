#pragma once
#include <string>
#include <vector>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <cstdint>

inline void encodeToSignals(const std::string& inFile, const std::string& outFile, uint8_t key) {
    std::ifstream in(inFile);
    std::stringstream buf; buf << in.rdbuf();
    std::string text = buf.str();

    const std::vector<std::string> glyphs = {"∑", "∇", "∆", "∫", "∏", "∂", "√", "∞", "≈", "≠", "≤", "≥", "⊕", "⊗", "⊥", "Ω"};
    std::ofstream out(outFile);
    out << "ΩB-SIG-V1Ω\n";

    for (size_t i = 0; i < text.size(); i++) {
        uint8_t enc = static_cast<uint8_t>(text[i]) ^ key ^ static_cast<uint8_t>((i * 7) & 0xFF);
        out << glyphs[(enc >> 4) & 0x0F] << std::hex << std::uppercase << std::setw(2) << std::setfill('0') << (int)enc << glyphs[enc & 0x0F];
        if ((i + 1) % 12 == 0) out << "\n";
    }
    out << "\nΩENDΩ\n";
}

inline std::string decodeFromSignals(const std::string& sigFile, uint8_t key) {
    std::ifstream in(sigFile);
    std::stringstream buf; buf << in.rdbuf();
    std::string raw = buf.str();

    std::string clean;
    size_t idx = 0;
    for (size_t i = 0; i < raw.size(); i++) {
        if (std::isxdigit(raw[i]) && i + 1 < raw.size() && std::isxdigit(raw[i + 1])) {
            std::string hexByte = raw.substr(i, 2);
            uint8_t enc = static_cast<uint8_t>(std::stoul(hexByte, nullptr, 16));
            char orig = static_cast<char>(enc ^ key ^ static_cast<uint8_t>((idx * 7) & 0xFF));
            clean.push_back(orig);
            idx++;
            i++;
        }
    }
    return clean;
}
