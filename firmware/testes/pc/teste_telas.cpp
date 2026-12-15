// Teste das telas no PC: a navegação (carrossel, 8 s, card), o desenho sem estourar nem sair do
// vidro, e o rosto em zoom 1 igual ao rosto sem passar pelas telas.
// Salva saida/telas.png: todas as telas, para olhar.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

#include "comum.h"
#include "pacote_teste.h"
#include "telas.h"

namespace {

using namespace telas;
using contratos::Registro;
constexpr int W = 412;
int falhas = 0;

void conferir(bool ok, const char* o_que) {
    if (!ok) falhas++;
    std::printf("  %-6s %s\n", ok ? "OK" : "FALHOU", o_que);
}

class NaRam : public colecao::Memoria {
public:
    std::vector<std::vector<uint8_t>> v = std::vector<std::vector<uint8_t>>(40);
    int ativo = -1;
    colecao::Leitura ler(int i, uint8_t b[contratos::TAM_REGISTRO]) override {
        if (v[i].empty()) return colecao::Leitura::Vazia;
        std::copy(v[i].begin(), v[i].end(), b);
        return colecao::Leitura::Boa;
    }
    bool gravar(int i, const uint8_t b[contratos::TAM_REGISTRO]) override {
        v[i].assign(b, b + contratos::TAM_REGISTRO);
        return true;
    }
    int ler_ativo() override { return ativo; }
    bool gravar_ativo(int i) override {
        ativo = i;
        return true;
    }
};

uint16_t destrocar(uint16_t v) { return uint16_t(v << 8 | v >> 8); }

std::vector<uint16_t> desenhar(const desenho::Lista& l, desenho::Cor fundo) {
    static const desenho::Cantos cantos(W, W);
    std::vector<uint8_t> mem(desenho::Quadro::bytes_necessarios(W, 24));
    std::vector<uint16_t> img(size_t(W) * W);
    for (int y0 = 0; y0 < W; y0 += 24) {
        desenho::Quadro q(W, W - y0 < 24 ? W - y0 : 24, mem.data());
        q.definir_escala(W / 412.f);
        q.definir_faixa(y0, W);
        q.limpar(fundo);
        desenho::desenhar_lista(q, l);
        q.cantos_redondos(cantos);
        q.para_rgb565(img.data() + y0 * W);
    }
    return img;
}

void navegacao() {
    std::printf("navegacao\n");
    Navegador n;
    double t = 100;
    auto andar = [&](double s) {
        for (const double f = t + s; t < f; t += 1 / 30.) n.passo(t);
    };
    conferir(n.tela() == Tela::Rosto && n.zoom(t) == 1, "comeca no rosto, inteiro");
    n.lado(1, t), andar(.1);
    conferir(n.tela() == Tela::Rosto && n.zoom(t) < 1, "a atual encolhe primeiro");
    andar(.5);
    conferir(n.tela() == Tela::Constelacao && n.zoom(t) == 1, "rosto -> constelacao");
    n.lado(1, t), andar(.6);
    conferir(n.tela() == Tela::Eu, "constelacao -> eu");
    n.lado(1, t), andar(.6);
    conferir(n.tela() == Tela::Rosto, "eu -> rosto (da a volta)");
    n.lado(-1, t), andar(.6);
    conferir(n.tela() == Tela::Eu, "rosto -> eu para o outro lado");
    for (int i = 0; i < 9; i++) n.rolar(1, 0, t);
    conferir(n.parte() == Parte::Ajustes, "eu rola ate ajustes e para");
    andar(7);
    conferir(n.tela() == Tela::Eu, "com 7 s parado ainda esta no eu");
    andar(2);
    conferir(n.tela() == Tela::Rosto, "com 8 s parado volta ao rosto");
    n.segurar(true), n.ir(Tela::Constelacao, t), andar(20);
    conferir(n.tela() == Tela::Constelacao, "presa: nao volta sozinha");
    n.rolar(1, 3, t);
    conferir(n.pagina() == 1, "troca de pagina");
    n.abrir_card(4, t), n.rolar(1, 3, t);
    conferir(n.card() == 4 && n.pagina() == 1, "com o card aberto a pagina nao anda");
    n.fechar_card(t);
    n.ir(Tela::Eu, t), n.ir(Tela::Constelacao, t);
    conferir(n.zoom(t) == 1, "desistir da troca volta inteira");
    conferir(paginas(0) == 1 && paginas(7) == 1 && paginas(8) == 2, "conta de paginas");
}

}  // namespace

int main(int argc, char** argv) {
    const std::string pasta = argc > 1 ? argv[1] : ".";
    navegacao();

    std::printf("desenho\n");
    const nebulosa::Pacote& P = pacote_teste::PACOTE;
    static nebulosa::Nascido nasc;
    if (nebulosa::nascer(P, "AB-3F9C-21E7-P", nebulosa::achar_arquetipo(P, "equilibrado"), nebulosa::PETG, nasc)) return 1;
    NaRam mem, mem_vazia;
    std::vector<colecao::Vaga> vagas(40), vagas2(40);
    colecao::Colecao c(mem, vagas.data(), 40), vazia(mem_vazia, vagas2.data(), 40);
    c.carregar(), vazia.carregar();
    for (int i = 0; i < 17; i++) {
        const bool amigo = i % 5 == 4;
        Registro r;
        r.tipo = i == 0 ? contratos::Tipo::Nativo : amigo ? contratos::Tipo::Amigo : contratos::Tipo::Ovo;
        r.flags = amigo ? 0 : contratos::MEU;
        r.arquetipo = uint8_t(i % P.n_arquetipos);
        r.dna = contratos::dobrar(contratos::fmix64(uint64_t(i) + 77));
        c.adicionar(r);
    }
    c.ativar(2);
    conferir(c.quantos() == 17 && vaga_na_posicao(c, 16) == 16 && vaga_na_posicao(c, 17) == -1, "colecao de teste");

    static Pintor pintor(P, W, [](size_t n) { return std::malloc(n); });
    conferir(pintor.pronto(), "memoria");

    constexpr int COL = 5, LIN = 3;
    std::vector<uint8_t> folha(size_t(W) * COL * W * LIN * 3);
    int k = 0;
    auto guardar = [&](const Papel& p, const char* o_que, bool rosto = false) {
        std::vector<uint16_t> img = desenhar(p.lista(), p.fundo());
        pintor.colar(img.data());
        char t[100];
        std::snprintf(t, sizeof(t), "%s: nada estoura nem sai do vidro (alcance %.0f de 206)", o_que, p.alcance());
        conferir(!p.estourou() && (rosto || p.alcance() <= 207.f), t);
        for (int y = 0; y < W; y++)
            for (int x = 0; x < W; x++) {
                const uint16_t v = destrocar(img[size_t(y) * W + x]);
                uint8_t* d = &folha[(size_t(k / COL * W + y) * W * COL + k % COL * W + x) * 3];
                d[0] = uint8_t((v >> 11) * 255 / 31);
                d[1] = uint8_t((v >> 5 & 63) * 255 / 63);
                d[2] = uint8_t((v & 31) * 255 / 31);
            }
        k++;
    };
    auto com_rostos = [&](int pagina, int card, float z) -> const Papel& {
        pintor.constelacao(&c, pagina, card, z);
        while (pintor.preparar_um()) {
        }
        return pintor.constelacao(&c, pagina, card, z);
    };
    nebulosa::Animador anim(nasc.b, 1);
    static nebulosa::Cena cena;
    anim.passo(1.f / 30);
    anim.montar(cena);
    {
        const auto a = desenhar(cena.lista(), cena.fundo);
        const Papel& p = pintor.rosto(cena, 1.f);
        const auto b = desenhar(p.lista(), p.fundo());
        int dif = 0;
        for (size_t i = 0; i < a.size(); i++) {
            const int x = int(i % W) - 206, y = int(i / W) - 206;
            if (x * x + y * y > 200 * 200) continue;  // a beirada do disco pode mudar um tom
            if (a[i] != b[i]) dif++;
        }
        char t[80];
        std::snprintf(t, sizeof(t), "rosto em zoom 1 igual ao original (%d pixels diferentes)", dif);
        conferir(dif == 0, t);
    }
    const char* V = "2.0.0-etapa.9";
    guardar(pintor.rosto(cena, 1.f), "rosto", true);
    guardar(pintor.rosto(cena, .4f), "rosto encolhendo", true);
    guardar(com_rostos(0, -1, 1.f), "constelacao");
    guardar(com_rostos(0, -1, .5f), "constelacao crescendo");
    guardar(com_rostos(2, -1, 1.f), "ultima pagina");
    guardar(com_rostos(0, 2, 1.f), "card do ativo");
    guardar(com_rostos(0, 3, 1.f), "card de outro meu");
    guardar(com_rostos(0, 4, 1.f), "card de amigo");
    guardar(pintor.constelacao(&vazia, 0, -1, 1.f), "constelacao vazia");
    guardar(pintor.eu(nasc, c.em(0), Parte::Dados, V, 1.f), "eu: dados");
    guardar(pintor.eu(nasc, c.em(0), Parte::Diario, V, 1.f), "eu: diario");
    guardar(pintor.eu(nasc, c.em(0), Parte::Dono, V, 1.f), "eu: dono");
    guardar(pintor.eu(nasc, c.em(0), Parte::Ajustes, V, 1.f), "eu: ajustes");
    guardar(pintor.eu(nasc, c.em(0), Parte::Dados, V, .5f), "eu encolhendo");
    {
        static Papel p;
        p.limpar({0, 0, 0});
        const char* L[] = {"ABCDEFGHIJ", "KLMNOPQRST", "UVWXYZ", "0123456789", "ÁÂÃÇÉÊÍÓÔÕÚ", "AB-3F 1/43 :."};
        for (int i = 0; i < 6; i++) p.texto(L[i], 206, 80.f + 50.f * float(i), 22, {255, 255, 255});
        guardar(p, "letras");
    }
    teste::salvar_png(pasta + "/saida/telas.png", folha.data(), W * COL, W * LIN);
    std::printf("%s (%d falhas)\n", falhas ? "FALHOU" : "PASSOU", falhas);
    return falhas ? 1 : 0;
}
