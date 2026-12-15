// Teste dos contratos no PC: C1 (códigos e sementes) e C7 (registro de 32 bytes).
// Lê os mesmos vetores que o site e a bancada: contracts/vetores/c1.txt e c7.txt.
#include <cstdio>
#include <cstring>
#include <fstream>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "contratos.h"
#include "sorteio.h"

namespace {

using namespace contratos;

int falhas = 0;
void confere(bool ok, const std::string& o_que) {
    std::printf("  %-6s %s\n", ok ? "OK" : "FALHOU", o_que.c_str());
    if (!ok) falhas++;
}

std::vector<std::vector<std::string>> vetores(const std::string& arquivo) {
    std::vector<std::vector<std::string>> saida;
    std::ifstream f(arquivo);
    for (std::string linha; std::getline(f, linha);) {
        if (linha.empty() || linha[0] == '#') continue;
        std::istringstream s(linha);
        std::vector<std::string> v;
        for (std::string t; s >> t;) v.push_back(t);
        if (!v.empty()) saida.push_back(v);
    }
    return saida;
}

uint64_t hex(const std::string& t) { return std::stoull(t, nullptr, 16); }
int dec(const std::string& t) { return std::stoi(t); }

std::vector<uint8_t> bytes(const std::string& t) {
    std::vector<uint8_t> b;
    for (size_t i = 0; i + 1 < t.size(); i += 2) b.push_back(uint8_t(hex(t.substr(i, 2))));
    return b;
}

std::string codigo(uint32_t dna) {
    char c[16];
    codigo_do_dna(dna, c);
    return c;
}

void teste_c1(const std::string& pasta) {
    std::printf("1. C1: codigos e sementes\n");
    int nativos = 0, aparelhos = 0, ovos = 0;
    for (const auto& v : vetores(pasta + "/c1.txt")) {
        const std::vector<uint8_t> mac = bytes(v.at(1));
        if (v[0] == "nativo") {
            const uint8_t l = uint8_t(dec(v.at(2))), p = uint8_t(dec(v.at(3))), t = uint8_t(dec(v.at(4)));
            const uint32_t dna = dna_nativo(mac.data(), l, p, t);
            confere(mistura_nativo(mac.data(), l, p, t) == hex(v.at(5)) && dna == hex(v.at(6)) && codigo(dna) == v.at(7),
                    "nativo " + v[1] + " linha " + v[2] + " tentativa " + v[4] + "  -> " + codigo(dna));
            char lido[9];
            confere(nebulosa::ler_codigo(v[7].c_str(), lido) && hex(lido) == dna, "o sorteio aceita " + v[7]);
            nativos++;
        } else if (v[0] == "aparelho") {
            confere(id_aparelho(mac.data()) == hex(v.at(2)), "id do aparelho " + v[1]);
            aparelhos++;
        } else if (v[0] == "ovo") {
            const uint32_t dna = dna_ovo(mac.data(), uint8_t(dec(v.at(2))), uint16_t(dec(v.at(3))), hex(v.at(4)));
            confere(dna == hex(v.at(5)) && codigo(dna) == v.at(6), "ovo " + v[3] + "  -> " + codigo(dna));
            ovos++;
        } else {
            confere(false, "linha desconhecida: " + v[0]);
        }
    }
    confere(nativos == 5 && aparelhos == 1 && ovos == 2, "leu todos os vetores do C1");

    std::set<uint32_t> vistos;
    for (int i = 0; i < 1000; i++) {
        const uint8_t mac[6] = {0x24, 0x0A, 0xC4, 0x12, uint8_t(i >> 8), uint8_t(i)};
        vistos.insert(dna_nativo(mac, 0, PACOTE_ED1, 0));
    }
    confere(vistos.size() == 1000, "1.000 placas com MAC em sequencia: 1.000 DNAs diferentes");
}

void teste_c7(const std::string& pasta) {
    std::printf("2. C7: registro de 32 bytes\n");
    int n = 0;
    uint8_t bom[TAM_REGISTRO] = {};
    for (const auto& v : vetores(pasta + "/c7.txt")) {
        Registro r;
        r.tipo = Tipo(dec(v.at(0)));
        r.flags = uint8_t(dec(v.at(1)));
        r.linha = uint8_t(dec(v.at(2)));
        r.pacote = uint8_t(dec(v.at(3)));
        r.arquetipo = uint8_t(dec(v.at(4)));
        r.extra = uint8_t(dec(v.at(5)));
        r.evento = uint8_t(dec(v.at(6)));
        r.dna = uint32_t(hex(v.at(7)));
        r.data = uint32_t(std::stoul(v.at(8)));
        r.pai_a = uint32_t(hex(v.at(9)));
        r.pai_b = uint32_t(hex(v.at(10)));
        r.origem = uint32_t(hex(v.at(11)));
        r.contador = uint16_t(dec(v.at(12)));
        const std::vector<uint8_t> esperado = bytes(v.at(13));
        uint8_t b[TAM_REGISTRO];
        escrever(r, b);
        confere(esperado.size() == TAM_REGISTRO && std::memcmp(b, esperado.data(), TAM_REGISTRO) == 0,
                "grava " + codigo(r.dna));
        Registro l;
        const bool leu = ler(b, l);
        confere(leu && l.tipo == r.tipo && l.flags == r.flags && l.linha == r.linha && l.pacote == r.pacote &&
                    l.arquetipo == r.arquetipo && l.extra == r.extra && l.evento == r.evento && l.dna == r.dna &&
                    l.data == r.data && l.pai_a == r.pai_a && l.pai_b == r.pai_b && l.origem == r.origem &&
                    l.contador == r.contador,
                "le   " + codigo(r.dna));
        std::memcpy(bom, b, TAM_REGISTRO);
        n++;
    }
    confere(n == 3, "leu todos os vetores do C7");

    // Os vetores não têm pais: confere a posição deles à parte.
    Registro filho;
    filho.tipo = Tipo::Filho;
    filho.pai_a = 0x11223344;
    filho.pai_b = 0xAABBCCDD;
    uint8_t f[TAM_REGISTRO];
    escrever(filho, f);
    const uint8_t pais[8] = {0x44, 0x33, 0x22, 0x11, 0xDD, 0xCC, 0xBB, 0xAA};
    Registro lido;
    confere(std::memcmp(f + 16, pais, 8) == 0 && ler(f, lido) && lido.pai_a == filho.pai_a && lido.pai_b == filho.pai_b,
            "pais nos bytes 16 a 23");

    const struct { int byte; uint8_t valor; const char* nome; } ruins[] = {
        {0, 2, "formato desconhecido"}, {1, 4, "tipo fora da tabela"}, {2, 0x10, "flag reservada"},
        {3, 2, "linha fora da tabela"}, {30, 1, "reservado"},          {31, 1, "reservado"}};
    for (const auto& x : ruins) {
        uint8_t b[TAM_REGISTRO];
        std::memcpy(b, bom, TAM_REGISTRO);
        b[x.byte] = x.valor;
        Registro r;
        r.dna = 123;
        confere(!ler(b, r) && r.dna == 123, std::string("recusa: ") + x.nome);
    }
    uint8_t apagada[TAM_REGISTRO], zerada[TAM_REGISTRO] = {};
    std::memset(apagada, 0xFF, TAM_REGISTRO);
    Registro r;
    confere(!ler(apagada, r) && !ler(zerada, r), "recusa: flash apagada e tudo zero");
}

}  // namespace

int main(int argc, char** argv) {
    const std::string pasta = std::string(argc > 1 ? argv[1] : ".") + "/../../../contracts/vetores";
    teste_c1(pasta);
    teste_c7(pasta);
    std::printf(falhas ? "FALHOU (%d falhas)\n" : "PASSOU (%d falhas)\n", falhas);
    return falhas ? 1 : 0;
}
