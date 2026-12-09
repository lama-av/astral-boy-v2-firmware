// Partes comuns dos testes no PC: PNG mínimo, ler arquivo, comparar imagens.
#pragma once
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

namespace teste {

constexpr int TAM = 240;

// ---- PNG mínimo (sem compressão), para não depender de nada ----
inline uint32_t crc_tabela[256];
inline void preparar_crc() {
    for (uint32_t n = 0; n < 256; n++) {
        uint32_t c = n;
        for (int k = 0; k < 8; k++) c = c & 1 ? 0xEDB88320u ^ (c >> 1) : c >> 1;
        crc_tabela[n] = c;
    }
}
inline void bloco(FILE* f, const char* tipo, const std::vector<uint8_t>& dados) {
    auto be32 = [&](uint32_t v) { uint8_t b[4] = {uint8_t(v >> 24), uint8_t(v >> 16), uint8_t(v >> 8), uint8_t(v)}; fwrite(b, 1, 4, f); };
    be32(uint32_t(dados.size()));
    uint32_t c = 0xFFFFFFFFu;
    auto soma = [&](const uint8_t* p, size_t n) { for (size_t i = 0; i < n; i++) c = crc_tabela[(c ^ p[i]) & 0xFF] ^ (c >> 8); };
    fwrite(tipo, 1, 4, f);
    soma(reinterpret_cast<const uint8_t*>(tipo), 4);
    if (!dados.empty()) fwrite(dados.data(), 1, dados.size(), f);
    soma(dados.data(), dados.size());
    be32(c ^ 0xFFFFFFFFu);
}
inline bool salvar_png(const std::string& arq, const uint8_t* rgb, int w, int h) {
    FILE* f = fopen(arq.c_str(), "wb");
    if (!f) return false;
    const uint8_t assinatura[8] = {137, 80, 78, 71, 13, 10, 26, 10};
    fwrite(assinatura, 1, 8, f);
    std::vector<uint8_t> ihdr = {uint8_t(w >> 24), uint8_t(w >> 16), uint8_t(w >> 8), uint8_t(w),
                                 uint8_t(h >> 24), uint8_t(h >> 16), uint8_t(h >> 8), uint8_t(h), 8, 2, 0, 0, 0};
    bloco(f, "IHDR", ihdr);
    std::vector<uint8_t> cru;
    for (int y = 0; y < h; y++) {
        cru.push_back(0);
        cru.insert(cru.end(), rgb + size_t(y) * w * 3, rgb + size_t(y + 1) * w * 3);
    }
    std::vector<uint8_t> z = {0x78, 0x01};
    uint32_t a = 1, b = 0;
    for (uint8_t v : cru) { a = (a + v) % 65521; b = (b + a) % 65521; }
    for (size_t i = 0; i < cru.size(); i += 65535) {
        size_t n = cru.size() - i < 65535 ? cru.size() - i : 65535;
        z.push_back(i + n == cru.size() ? 1 : 0);
        z.push_back(uint8_t(n)); z.push_back(uint8_t(n >> 8));
        z.push_back(uint8_t(~n)); z.push_back(uint8_t(~n >> 8));
        z.insert(z.end(), cru.begin() + i, cru.begin() + i + n);
    }
    uint32_t ad = (b << 16) | a;
    for (int s = 24; s >= 0; s -= 8) z.push_back(uint8_t(ad >> s));
    bloco(f, "IDAT", z);
    bloco(f, "IEND", {});
    fclose(f);
    return true;
}

inline std::vector<uint8_t> ler(const std::string& arq) {
    std::vector<uint8_t> v;
    FILE* f = fopen(arq.c_str(), "rb");
    if (!f) return v;
    fseek(f, 0, SEEK_END);
    v.resize(size_t(ftell(f)));
    fseek(f, 0, SEEK_SET);
    if (fread(v.data(), 1, v.size(), f) != v.size()) v.clear();
    fclose(f);
    return v;
}

struct Comparacao {
    int pior = 0;      // maior diferença num canal (0 a 255)
    double media = 0;  // diferença média por canal
    double ate4 = 0;   // % de pixels com todos os canais a no máximo 4 de distância
};

inline Comparacao comparar(const uint8_t* a, const uint8_t* b) {
    Comparacao r;
    long long soma = 0;
    int bons = 0;
    for (int i = 0; i < TAM * TAM; i++) {
        int pior_px = 0;
        for (int c = 0; c < 3; c++) {
            int d = std::abs(int(a[3 * i + c]) - int(b[3 * i + c]));
            soma += d;
            pior_px = d > pior_px ? d : pior_px;
        }
        r.pior = pior_px > r.pior ? pior_px : r.pior;
        bons += pior_px <= 4;
    }
    r.media = double(soma) / (TAM * TAM * 3);
    r.ate4 = 100.0 * bons / (TAM * TAM);
    return r;
}

inline void mostrar(const char* rotulo, const Comparacao& c, bool ok) {
    std::printf("  %-6s %-34s iguais (ate 4): %6.2f%%  media: %.3f  pior: %3d\n", ok ? "OK" : "FALHOU", rotulo,
                c.ate4, c.media, c.pior);
}

}  // namespace teste
