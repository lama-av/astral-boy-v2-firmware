// Teste das telas no PC: os gestos do dedo, a navegação (carrossel, 8 s, card, troca de rosto), o
// swipe, e o desenho sem estourar nem sair do vidro.
// Salva saida/telas.png: todas as telas, para olhar.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

#include "comum.h"
#include "cristal.h"
#include "festa.h"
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

using Fim = Navegador::Fim;
using TG = Gestos::Tipo;

// Um dedo de mentira: vai de (x0, y0) a (x1, y1) em `dura` s, lido a cada 33 ms, e solta.
struct Dedo {
    Navegador n;
    Gestos g;
    Navegador::Contexto c{17, 2, 5, 3};
    double t = 100;
    int toques = 0, carinhos = 0, rosto = -1;
    Dir comecou = Dir::Nenhuma;
    void quadro(bool em, float x, float y) {
        const Lugar antes = n.destino();
        if (n.passo(t) == Fim::Chegou && antes.rosto >= 0) rosto = antes.rosto;
        const auto s = g.passo(em, x, y, t,
                               n.lugar().tela == Tela::Rosto ? Gestos::Modo::Rosto
                               : n.lugar().tela == Tela::Constelacao && n.lugar().card < 0 ? Gestos::Modo::Mapa
                               : n.lugar().tela == Tela::Astrolabio && n.lugar().signo == RODA ? Gestos::Modo::Roda
                                                                                          : Gestos::Modo::Livre,
                               n.em_troca() && comecou == Dir::Nenhuma);
        if (s.tipo == TG::Comecou && n.comecar(s.dir, c, t)) comecou = s.dir;
        if (s.tipo == TG::Arrastou) n.arrastar(s.valor, t);
        if (s.tipo == TG::Soltou) n.soltar(s.valor, t), comecou = Dir::Nenhuma;
        if (s.tipo == TG::Girou) n.girar(s.valor, t);
        if (s.tipo == TG::Largou) n.largar(s.valor, t);
        if (s.tipo == TG::Apontou) n.mover(s.vizinho, c.quantos, t);
        toques += s.tipo == TG::Tocou;
        carinhos += s.carinho;
        t += .033;
    }
    void andar(double s) {
        for (const double f = t + s; t < f;) quadro(false, 0, 0);
    }
    void passar(float x0, float y0, float x1, float y1, double dura, bool falha = false) {
        const double ini = t;
        int i = 0;
        while (t - ini <= dura) {
            const float k = float((t - ini) / dura);
            quadro(!(falha && ++i % 4 == 2), x0 + (x1 - x0) * k, y0 + (y1 - y0) * k);
        }
        andar(.6);
    }
    Tela tela() const { return n.lugar().tela; }
};

void navegacao() {
    std::printf("gestos e navegacao\n");
    {
        Dedo d;
        d.passar(400, 206, 150, 210, .3);
        conferir(d.tela() == Tela::Constelacao && !d.carinhos, "da borda direita para dentro: constelacao");
        conferir(d.n.lugar().foco == 2, "a camera comeca no rosto ativo");
        d.passar(400, 206, 160, 200, .3);
        conferir(d.tela() == Tela::Astrolabio && d.n.lugar().signo == 3, "outra vez, da borda: jornada, no signo atual");
        d.passar(206, 100, 206, 320, .3);
        conferir(d.n.lugar().signo == RODA && d.tela() == Tela::Astrolabio, "para baixo: afasta para a roda");
        conferir(d.n.lugar().foco == 3 && d.n.roda(d.t) == 3, "a roda abre com o signo de onde veio no topo");
        // um dedo em volta do centro, de a0 a a1 graus (0 = topo, horario), parando antes de soltar ou nao
        const auto arco = [&](float a0, float a1, double dura, bool para, float r = 150) {
            for (double ini = d.t; d.t - ini <= dura + (para ? .3 : 0);) {
                const float k = std::fmin(1.f, float((d.t - ini) / dura)), a = (a0 + (a1 - a0) * k - 90) * 3.14159265f / 180;
                d.quadro(true, 206 + r * std::cos(a), 206 + r * std::sin(a));
            }
            d.andar(1.2);
        };
        arco(-40, 22, .6, true);
        conferir(d.n.lugar().foco == 1 && d.n.roda(d.t) == 1, "gira 2 casas para a direita: chega o signo de 2 antes");
        arco(40, -80, 1, true);
        conferir(d.n.lugar().foco == 5, "gira 4 casas para a esquerda: 4 depois");
        arco(150, 220, .6, true);
        conferir(d.n.lugar().foco == 3, "por baixo, o dedo tambem leva a roda junto");
        arco(0, 40, .12, false);
        conferir(d.n.lugar().foco != 3 && d.n.lugar().foco != 2 && !d.n.roda_andando(d.t), "solto com embalo: continua rodando e para num signo");
        d.n.girar_ate(0, d.t), d.andar(1.2), d.n.girar_ate(11, d.t);
        d.andar(.1);
        conferir(d.n.lugar().foco == 11 && d.n.roda(d.t) < 0, "de Aries a Peixes pelo lado curto");
        d.andar(1), d.n.negar(d.t);
        conferir(d.n.roda(d.t) != d.n.roda(d.t + 1) && d.n.roda(d.t + 1) == -1 && d.n.lugar().foco == 11, "bloqueado: da um tranquinho e volta");
        d.andar(1), d.toques = 0;
        d.passar(206, 56, 206, 56, .1);
        conferir(d.toques == 1 && d.tela() == Tela::Astrolabio, "toque na roda");
        d.passar(400, 206, 160, 200, .3);
        conferir(d.tela() == Tela::Cristais, "na roda, da borda para dentro troca de tela");
        d.n.ir(Tela::Astrolabio, d.t, RODA), d.andar(.6);
        d.n.abrir_signo(7, d.t), d.andar(.6);
        conferir(d.n.lugar().signo == 7, "entra num signo");
        d.passar(400, 206, 160, 200, .3);
        conferir(d.tela() == Tela::Cristais && d.n.lugar().signo == 0, "outra vez: cristais");
        d.passar(400, 206, 160, 200, .3);
        conferir(d.tela() == Tela::Eu, "outra vez: eu");
        d.passar(300, 206, 60, 200, .3);
        conferir(d.tela() == Tela::Rosto, "outra vez: volta ao rosto (carrossel)");
        d.passar(12, 206, 260, 200, .3);
        conferir(d.tela() == Tela::Eu, "da borda esquerda: eu, pelo outro lado");
        d.passar(12, 206, 260, 200, .3);
        conferir(d.tela() == Tela::Cristais, "e antes do eu, os cristais");
    }
    {
        Dedo d;
        d.passar(100, 206, 320, 206, .4);
        conferir(d.tela() == Tela::Rosto && d.carinhos > 5 && d.toques == 0, "deslizar no meio do rosto: so carinho");
        d.carinhos = 0;
        d.passar(206, 206, 206, 206, .1);
        conferir(d.carinhos > 0 && d.tela() == Tela::Rosto, "toque rapido no meio vai para o bichinho");
        d.passar(400, 206, 398, 206, .1);
        conferir(d.toques == 1 && d.tela() == Tela::Rosto, "toque rapido na borda do rosto: cutucada, nao troca");
        d.carinhos = 0;
        d.passar(400, 206, 400, 206, 1);
        conferir(d.carinhos > 10 && d.toques == 1, "dedo parado na borda do rosto: carinho");
        d.passar(400, 206, 385, 260, .3);
        conferir(d.tela() == Tela::Rosto, "pouquinho e devagar: estica e volta");
        d.passar(400, 206, 320, 206, .12);
        conferir(d.tela() == Tela::Constelacao, "curto e rapido: troca");
    }
    {
        Dedo d;
        d.passar(400, 206, 150, 210, .4, true);
        conferir(d.tela() == Tela::Constelacao && d.toques == 0, "leituras que falham no meio nao cortam o swipe");
        const auto esta_em = [&](int q, int r) { return d.n.lugar().foco == indice_da({q, r}); };
        conferir(esta_em(1, -1), "foco no 2");
        d.passar(206, 206, 120, 206, .2);
        conferir(esta_em(2, -1) && d.tela() == Tela::Constelacao, "puxa o mapa para a esquerda: vizinho da direita");
        d.passar(180, 206, 220, 275, .2);
        conferir(esta_em(2, -2), "puxa para baixo e direita: vizinho de cima, a esquerda");
        d.passar(206, 206, 206 + 60, 206 - 90, .2);
        conferir(esta_em(1, -1), "puxa para cima e direita: vizinho de baixo, a esquerda");
        for (int i = 0; i < 6; i++) d.passar(206, 206, 266, 116, .2);
        conferir(d.n.lugar().foco < 17 && !d.n.camera_andando(d.t), "no fim do mapa: puxa e fica");
        d.passar(206, 206, 206, 206, .9);
        conferir(d.toques == 0, "segurar parado nao e toque");
        d.passar(206, 200, 206, 200, .1);
        conferir(d.toques == 1, "toque rapido");
        d.n.abrir_card(4, d.t), d.andar(.6);
        conferir(d.n.lugar().card == 4, "abre o card");
        d.passar(206, 100, 206, 320, .3);
        conferir(d.n.lugar().card == -1 && d.tela() == Tela::Constelacao, "para baixo fecha o card");
        d.andar(6.5);
        conferir(d.tela() == Tela::Constelacao, "7 s parado: ainda esta la");
        d.andar(2);
        conferir(d.tela() == Tela::Rosto, "8 s parado: volta ao rosto");
    }
    {
        Dedo d;
        d.passar(206, 405, 206, 150, .3);
        conferir(d.rosto == 5 && d.tela() == Tela::Rosto, "de baixo para cima no rosto: proximo bichinho");
        d.rosto = -1, d.c.proximo_rosto = -1;
        d.passar(206, 405, 206, 150, .3);
        conferir(d.rosto == -1 && !d.n.em_troca(), "sem outro bichinho: estica e volta");
        d.passar(206, 8, 206, 250, .3);
        conferir(d.tela() == Tela::Relogio, "da borda de cima para baixo: relogio");
        d.passar(300, 206, 60, 206, .3);
        conferir(d.tela() == Tela::Relogio, "para o lado no relogio: nada");
        d.andar(4);
        conferir(d.tela() == Tela::Relogio, "o relogio ainda esta la");
        d.andar(1.5);
        conferir(d.tela() == Tela::Rosto, "5 s: o relogio some");
        d.passar(206, 8, 206, 250, .3), d.passar(206, 300, 206, 80, .3);
        conferir(d.tela() == Tela::Rosto && d.rosto == -1, "para cima: fecha o relogio");
        d.n.ir(Tela::Eu, d.t), d.andar(.6);
        for (int i = 0; i < 6; i++) d.n.passar(Dir::Cima, d.c, d.t), d.andar(.6);
        conferir(d.n.lugar().parte == int(Parte::Ajustes), "eu vai ate ajustes e para");
        d.n.segurar(true), d.andar(20);
        conferir(d.tela() == Tela::Eu, "presa: nao volta sozinha");
    }
    conferir(lugar_em(206, 200) == 0 && lugar_em(206, 400) == -1 && lugar_em(336, 206) == 1 && lugar_em(271, 94) == 2,
             "qual rostinho foi tocado");
    {
        bool ok = true;
        for (int i = 0; i < 700; i++) {
            ok &= indice_da(celula(i)) == i;
            if (i) ok &= distancia(celula(i), celula(i - 1)) <= 2;
        }
        for (int i = 0; i < 600; i++) ok &= distancia(celula(i), {}) <= 14;
        conferir(ok, "espiral: 600 rostos, um por casa, do centro para fora");
        ok = true;
        for (int k = 0; k < 6; k++) {
            const float a = float(k) * 3.14159265f / 3 + .4f;
            const Celula v = vizinha({}, k);
            ok &= direcao(std::cos(a), -std::sin(a)) == k && distancia(v, {}) == 1;
            ok &= direcao(float(v.q) + float(v.r) / 2, float(v.r) * .866f) == k;
        }
        conferir(ok, "o gesto escolhe a direcao mais proxima");
    }
    {
        const uint16_t a[4] = {1, 2, 3, 4}, b[4] = {5, 6, 7, 8};
        uint16_t p[4];
        const auto e = [&](int i, int j, int k, int l) { return p[0] == i && p[1] == j && p[2] == k && p[3] == l; };
        deslizar(p, a, b, 2, Dir::Esquerda, .5f);
        bool ok = e(2, 5, 4, 7);
        deslizar(p, a, b, 2, Dir::Direita, .5f), ok &= e(6, 1, 8, 3);
        deslizar(p, a, b, 2, Dir::Cima, .5f), ok &= e(3, 4, 5, 6);
        deslizar(p, a, b, 2, Dir::Baixo, .5f), ok &= e(7, 8, 1, 2);
        deslizar(p, a, nullptr, 2, Dir::Cima, .5f), ok &= e(3, 4, 0, 0);
        deslizar(p, a, b, 2, Dir::Baixo, 1.f), ok &= e(5, 6, 7, 8);
        conferir(ok, "as duas fotos coladas, nas 4 direcoes");
        deslizar(p, a, b, 2, Dir::Baixo, .5f, true), ok = e(7, 8, 3, 4);
        deslizar(p, a, b, 2, Dir::Cima, .5f, true), ok &= e(3, 4, 7, 8);
        {
            constexpr int L = 40;
            std::vector<uint16_t> x(L * L), y(L * L), z(L * L);
            for (int i = 0; i < L * L; i++) x[i] = uint16_t(i + 1);
            girar(y.data(), x.data(), L, 0, 0, L);
            girar(z.data(), x.data(), L, 3.14159265f, 0, L);
            conferir(y == x && std::equal(z.begin(), z.end(), x.rbegin()), "girar: parado e meia volta exatos");
            girar(y.data(), x.data(), L, 3.14159265f / 2, 0, L);
            conferir(y[L - 1] == x[0] && y[0] == x[(L - 1) * L], "girar: um quarto de volta, sentido horario");
        }
        conferir(ok, "relogio: desce por cima e sobe, com a outra foto parada");
    }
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

    constexpr int COL = 6, LIN = 9;
    std::vector<uint8_t> folha(size_t(W) * COL * W * LIN * 3);
    int k = 0;
    auto colar_na_folha = [&](const std::vector<uint16_t>& img) {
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
    auto guardar = [&](const Papel& p, const char* o_que) {
        std::vector<uint16_t> img = desenhar(p.lista(), p.fundo());
        pintor.colar(img.data());
        char t[100];
        std::snprintf(t, sizeof(t), "%s: nada estoura nem sai do vidro (alcance %.0f de 206)", o_que, p.alcance());
        conferir(!p.estourou() && p.alcance() <= 207.f, t);
        colar_na_folha(img);
    };
    auto com_festa = [&](int marco, float t) {
        const nebulosa::Cena* r = pintor.rosto_de(*c.em(3));
        std::vector<uint16_t> img = desenhar(r->lista(), r->fundo);
        festa(img.data(), W, t, marco);
        colar_na_folha(img);
    };
    // card >= 0: o card; senão o mapa com a câmera `andou` casas para a direita do foco
    auto com_rostos = [&](int foco, int card, float andou = 0) -> const Papel& {
        const Celula m = celula(foco);
        const auto fazer = [&]() -> const Papel& {
            return card >= 0 ? pintor.card(&c, card, "16 dez 2026") : pintor.constelacao(&c, foco, {float(m.q) + andou, float(m.r)});
        };
        fazer();
        while (pintor.preparar_um() != Pintor::Feito::Nada) {
        }
        return fazer();
    };
    const char* V = "2.0.0-etapa.9";
    {
        pintor.constelacao(&c, 0, {});
        pintor.antecipar(&c, 0, 2);
        int vista = 0, escondido = 0;
        for (Pintor::Feito f; (f = pintor.preparar_um()) != Pintor::Feito::Nada;)
            (f == Pintor::Feito::AVista ? vista : escondido)++;
        conferir(vista == 7 && escondido == 10, "faz primeiro os 7 a vista, depois os do anel seguinte");
        pintor.constelacao(&c, 1, {1, 0});
        conferir(pintor.preparar_um() == Pintor::Feito::Nada, "o vizinho ja chega com todos prontos");
        conferir(pintor.rosto_de(*c.em(3)) != nullptr, "rosto inteiro de um guardado");
    }
    guardar(com_rostos(0, -1), "constelacao");
    guardar(com_rostos(1, -1, -.5f), "camera no meio do caminho");
    guardar(com_rostos(2, -1), "foco no ativo");
    guardar(com_rostos(16, -1), "fim do mapa");
    guardar(com_rostos(0, 2), "card do ativo");
    guardar(com_rostos(0, 3), "card de outro meu");
    guardar(com_rostos(0, 4), "card de amigo");
    guardar(pintor.constelacao(&vazia, 0, {}), "constelacao vazia");
    const auto jorn = [&](uint32_t passos, int s, float topo = 0) -> const Papel& {
        pintor.astrolabio(passos, s, topo, c.em(2));
        while (pintor.preparar_um() != Pintor::Feito::Nada) {
        }
        return pintor.astrolabio(passos, s, topo, c.em(2));
    };
    const auto chegar = [](int signo, int estrela, float parte) {
        uint32_t p = 0;
        int f = 0;
        for (int s = 0; s < signo; s++)
            for (int e = 0; e < jornada::signo(s).n; e++) p += jornada::meta(f++);
        for (int e = 0; e < estrela; e++) p += jornada::meta(f++);
        return p + uint32_t(parte * float(jornada::meta(f)));
    };
    guardar(jorn(0, 0), "jornada: comeco");
    for (int s = 0; s < 12; s++) guardar(jorn(chegar(s, jornada::signo(s).n / 2, .5f), s), jornada::signo(s).nome);
    guardar(jorn(chegar(4, 8, .9f), 1), "jornada: signo completo");
    guardar(jorn(chegar(4, 5, .5f), RODA, 4), "roleta: no signo atual");
    guardar(jorn(chegar(4, 5, .5f), RODA, 3.6f), "roleta: girando");
    guardar(jorn(chegar(4, 5, .5f), RODA, 1), "roleta: num signo completo");
    guardar(jorn(chegar(4, 5, .5f), RODA, -3), "roleta: num bloqueado");
    guardar(jorn(0, RODA, 0), "roleta: comeco");
    guardar(jorn(0, RODA, 1), "roleta: comeco, no bloqueado");
    {
        jornada::Cristais x, y, z;
        x.andar(22, 0), y.andar(1000, 0), z.andar(60000, 0);
        guardar(pintor.cristais(x, 0, 0), "cristais: nenhum");
        guardar(pintor.cristais(x, 22, 0), "cristais: o primeiro enchendo");
        guardar(pintor.cristais(y, 1000, .7), "cristais: cheio");
        for (int i = 0; i < 4; i++) y.abriu(i);
        y.escolher(6), y.andar(150, 1000);
        guardar(pintor.cristais(y, 1150, 0), "cristais: raro");
        z.escolher(5);
        guardar(pintor.cristais(z, 60000, 0), "cristais: lendario, 9 na mao");
        guardar(pintor.cristais(z, 60000, 0, 1.2f), "cristais: despertando");
        bool cabe = true;
        for (float t = 0; t < BRANCO_S; t += .04f) {
            const Papel& p = pintor.cristais(z, 60000, 0, t);
            cabe &= !p.estourou() && p.alcance() <= 207;
        }
        conferir(cabe, "cristais: o despertar inteiro cabe na lista de desenho");
        conferir(cristal_em(206, 160, 1) == NO_CENTRO && cristal_em(206, 160, 0) == -1 && cristal_em(206, 338, 9) == 4 &&
                 cristal_em(90, 338, 9) == 0 && cristal_em(90, 338, 3) == -1, "qual cristal foi tocado");
        std::vector<uint16_t> q(size_t(W) * W + 1, 0x1234);
        clarao(q.data(), W, 1);
        conferir(q[0] == 0xFFFF && q[size_t(W) * W - 1] == 0xFFFF && q.back() == 0x1234, "clarao: branco, so dentro do quadro");
        conferir(forca_do_clarao(0) == 0 && forca_do_clarao(BRANCO_S) > .99f && forca_do_clarao(DESPERTAR_S) < .01f, "clarao: sobe e desce");
        bool arco_ok = true;
        for (float f : {.1f, .25f, .4f, .6f, .75f, .9f, 1.f}) {
            std::vector<uint16_t> r(size_t(W) * W, 0);
            aro(r.data(), W, f, {255, 255, 255}, 1);
            int cheios = 0, n = 0;
            for (int g = 0; g < 360; g += 2) {
                const float a = (float(g) + 1 - 90) * 3.14159265f / 180;
                const bool tem = r[size_t(std::lround(205.5f + 200 * std::sin(a))) * W + size_t(std::lround(205.5f + 200 * std::cos(a)))] != 0;
                cheios += tem, n++;
                if (std::fabs((float(g) + 1) / 360 - f) > .02f) arco_ok &= tem == ((float(g) + 1) / 360 < f);
            }
        }
        conferir(arco_ok, "aro: vai do topo, no sentido horario, ate a fracao certa");
    }
    guardar(pintor.astrolabio(5, 0, 0, nullptr), "jornada: sem bichinho guardado");
    {
        bool cabe = true;
        for (int s = 0; s < 12; s++)
            for (int e = 0; e < jornada::signo(s).n; e++)
                for (float f : {0.f, .99f}) {
                    const Papel& p = pintor.astrolabio(chegar(s, e, f), s, 0, nullptr);
                    cabe &= !p.estourou() && p.alcance() <= 200;
                }
        conferir(cabe, "jornada: todas as fases cabem no vidro");
        conferir(casa_em(206, 56) == 0 && casa_em(206, 206) == 0 && casa_em(356, 206) == 3 && casa_em(206, 110) == -1, "qual signo foi tocado");
    }
    Sobre so, so100;
    so.versao = so100.versao = V;
    so.dias = so.dias_vida = 12;
    so100.dias = so100.dias_vida = 100;
    so100.encontros = false, so100.silencioso = true, so100.volume = 5, so100.toque = 2;
    guardar(pintor.eu(nasc, c.em(0), Parte::Dados, so), "eu: dados");
    guardar(pintor.eu(nasc, c.em(0), Parte::Diario, so), "eu: diario");
    guardar(pintor.eu(nasc, c.em(0), Parte::Diario, so100), "eu: diario aos 100 dias");
    guardar(pintor.eu(nasc, c.em(0), Parte::Dono, so), "eu: dono");
    guardar(pintor.eu(nasc, c.em(0), Parte::Ajustes, so), "eu: ajustes");
    guardar(pintor.eu(nasc, c.em(0), Parte::Ajustes, so100), "eu: ajustes em silencio");
    conferir(ajuste_em(206, 122) == Ajuste::Silencioso && ajuste_em(300, 170) == Ajuste::Volume &&
             ajuste_em(120, 220) == Ajuste::Toque &&
             ajuste_em(300, 272) == Ajuste::Encontros, "toque em cada ajuste");
    conferir(ajuste_em(206, 70) == Ajuste::N && ajuste_em(206, 314) == Ajuste::N && ajuste_em(20, 122) == Ajuste::N, "toque fora dos ajustes");
    {
        static Papel p;
        p.limpar({0, 0, 0});
        const char* L[] = {"ABCDEFGHIJ", "KLMNOPQRST", "UVWXYZ", "0123456789", "ÁÂÃÇÉÊÍÓÔÕÚ", "AB-3F 1/43 :."};
        for (int i = 0; i < 6; i++) p.texto(L[i], 206, 80.f + 50.f * float(i), 22, {255, 255, 255});
        guardar(p, "letras");
    }
    tm quando = {};
    quando.tm_hour = 20, quando.tm_min = 48, quando.tm_mday = 28, quando.tm_mon = 1, quando.tm_wday = 6;
    guardar(pintor.relogio(nasc.b.fundo, &quando), "relogio");
    guardar(pintor.relogio({250, 250, 250}, &quando), "relogio claro");
    guardar(pintor.relogio(nasc.b.fundo, nullptr), "relogio sem hora");
    com_festa(7, 2.5f);
    com_festa(30, 3);
    com_festa(100, 3.5f);
    {
        Festas f = {};
        conferir(marco_de(6) == 0 && marco_de(7) == 7 && marco_de(29) == 7 && marco_de(30) == 30 && marco_de(400) == 100, "marcos: 7, 30 e 100");
        conferir(!f.fazer(1, 0) && f.fazer(1, 7) && !f.fazer(1, 7), "festa: uma vez por marco");
        conferir(f.fazer(2, 7) && f.fazer(1, 30) && !f.fazer(1, 7) && !f.fazer(1, 30), "festa: cada bichinho tem a sua");
        for (uint32_t d = 10; d < 100; d++) f.fazer(d, 100);
        conferir(!f.fazer(99, 100) && f.fazer(1, 30), "festa: a lista cheia troca os mais antigos");
        std::vector<uint16_t> so(size_t(W) * W + 1, 0x1234), antes = so;
        festa(so.data(), W, -1, 100), festa(so.data(), W, float(FESTA_S), 100);
        conferir(so == antes, "festa: antes e depois, nada muda");
        for (float t = 0; t < FESTA_S; t += .05f) festa(so.data(), W, t, 100);
        conferir(so != antes && so.back() == 0x1234, "festa: desenha so dentro do quadro");
    }
    teste::salvar_png(pasta + "/saida/telas.png", folha.data(), W * COL, W * LIN);
    std::printf("%s (%d falhas)\n", falhas ? "FALHOU" : "PASSOU", falhas);
    return falhas ? 1 : 0;
}
