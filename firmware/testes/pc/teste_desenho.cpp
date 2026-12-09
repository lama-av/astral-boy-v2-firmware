// Teste do desenhador no PC: desenha o rosto padrão e a cartela com o mesmo código da placa
// e compara pixel a pixel com o que o navegador (editor Nebulosa) desenhou.
// Também compara com a conta exata (referencia_exata.h), que diz se o desenhador está certo.
// Rodar com rodar.ps1. Salva em saida/: <cena>-placa.png e <cena>-comparar.png
// (editor | conta exata | desenhador da placa | diferença placa x exata aumentada 8 vezes).
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

#include "cartela.h"
#include "desenho.h"
#include "referencia_exata.h"
#include "rosto_teste.h"

namespace {

constexpr int TAM = 240;

// ---- PNG mínimo (sem compressão), para não depender de nada ----
uint32_t crc_tabela[256];
void preparar_crc() {
    for (uint32_t n = 0; n < 256; n++) {
        uint32_t c = n;
        for (int k = 0; k < 8; k++) c = c & 1 ? 0xEDB88320u ^ (c >> 1) : c >> 1;
        crc_tabela[n] = c;
    }
}
void bloco(FILE* f, const char* tipo, const std::vector<uint8_t>& dados) {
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
bool salvar_png(const std::string& arq, const uint8_t* rgb, int w, int h) {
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

std::vector<uint8_t> ler(const std::string& arq) {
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

Comparacao comparar(const uint8_t* a, const uint8_t* b) {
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

void mostrar(const char* rotulo, const Comparacao& c, bool ok) {
    std::printf("  %-6s %-34s iguais (ate 4): %6.2f%%  media: %.3f  pior: %3d\n", ok ? "OK" : "FALHOU", rotulo,
                c.ate4, c.media, c.pior);
}

// Portões. Contra a conta exata: apertado (o desenhador tem que estar certo). Sobram poucos
// pixels diferentes por duas aproximações conhecidas, as mesmas dos navegadores: canto agudo de
// traço (a cobertura supõe borda reta dentro do pixel) e pixel onde a borda da forma cruza a borda
// do recorte (as coberturas são multiplicadas, não intersectadas).
// Contra o editor: mais folgado, porque o próprio navegador foge da conta exata nas bordas
// (recorte encolhido em quase meio pixel, traços de polígono diferentes dos de arco).
constexpr double EXATO_MIN_ATE4 = 99.0, EXATO_MAX_MEDIA = 0.15;
constexpr double EDITOR_MIN_ATE4 = 96.0, EDITOR_MAX_MEDIA = 0.6;

bool testar(const char* nome, const desenho::Lista& lista, const std::string& pasta) {
    std::printf("%s\n", nome);
    std::vector<uint8_t> memoria(desenho::Quadro::bytes_necessarios(TAM, TAM));
    desenho::Quadro q(TAM, TAM, memoria.data());
    q.definir_escala(TAM / 412.f);
    auto t0 = std::chrono::steady_clock::now();
    q.limpar({0, 0, 0});
    desenho::desenhar_lista(q, lista);
    q.cantos_redondos();
    double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
    const uint8_t* nosso = q.rgb();

    std::vector<uint8_t> exato(size_t(TAM) * TAM * 3);
    referencia::desenhar(exato.data(), TAM, lista, TAM / 412.f);

    std::vector<uint8_t> editor = ler(pasta + "/" + nome + "-240.rgb");
    if (editor.size() != size_t(TAM) * TAM * 3) {
        std::printf("  FALTA %s-240.rgb (rode ferramentas/rosto-teste/gravar.mjs)\n", nome);
        return false;
    }

    Comparacao c_exato = comparar(nosso, exato.data());
    Comparacao c_editor = comparar(nosso, editor.data());
    Comparacao c_ref = comparar(exato.data(), editor.data());
    bool ok_exato = c_exato.ate4 >= EXATO_MIN_ATE4 && c_exato.media <= EXATO_MAX_MEDIA;
    bool ok_editor = c_editor.ate4 >= EDITOR_MIN_ATE4 && c_editor.media <= EDITOR_MAX_MEDIA;
    mostrar("placa x conta exata", c_exato, ok_exato);
    mostrar("placa x editor (navegador)", c_editor, ok_editor);
    std::printf("  (info)  conta exata x editor (navegador)  iguais (ate 4): %6.2f%%  media: %.3f  pior: %3d\n",
                c_ref.ate4, c_ref.media, c_ref.pior);
    std::printf("  tempo para desenhar no PC: %.2f ms\n", ms);

    // Imagem lado a lado: editor | conta exata | placa | diferença placa x exata (8 vezes)
    std::vector<uint8_t> lado(size_t(TAM) * 4 * TAM * 3);
    for (int y = 0; y < TAM; y++) {
        for (int x = 0; x < TAM; x++) {
            size_t i = (size_t(y) * TAM + x) * 3;
            uint8_t* l = lado.data() + (size_t(y) * TAM * 4 + x) * 3;
            for (int c = 0; c < 3; c++) {
                l[c] = editor[i + c];
                l[TAM * 3 + c] = exato[i + c];
                l[TAM * 6 + c] = nosso[i + c];
                int d8 = std::abs(int(nosso[i + c]) - int(exato[i + c])) * 8;
                l[TAM * 9 + c] = uint8_t(d8 > 255 ? 255 : d8);
            }
        }
    }
    salvar_png(pasta + "/saida/" + nome + "-placa.png", nosso, TAM, TAM);
    salvar_png(pasta + "/saida/" + nome + "-comparar.png", lado.data(), TAM * 4, TAM);
    if (FILE* f = fopen((pasta + "/saida/" + nome + "-placa.rgb").c_str(), "wb")) {
        fwrite(nosso, 1, size_t(TAM) * TAM * 3, f);
        fclose(f);
    }
    if (FILE* f = fopen((pasta + "/saida/" + nome + "-exato.rgb").c_str(), "wb")) {
        fwrite(exato.data(), 1, exato.size(), f);
        fclose(f);
    }
    return ok_exato && ok_editor;
}

}  // namespace

int main(int argc, char** argv) {
    preparar_crc();
    std::string pasta = argc > 1 ? argv[1] : ".";
    struct Cena { const char* nome; const desenho::Lista* lista; };
    const Cena cenas[] = {{"rosto", &rosto_teste::LISTA}, {"cartela", &cartela::LISTA}};
    bool passou = true;
    for (const Cena& c : cenas) passou = testar(c.nome, *c.lista, pasta) && passou;
    std::printf("RESULTADO: %s\n", passou ? "PASSOU" : "FALHOU");
    return passou ? 0 : 1;
}
