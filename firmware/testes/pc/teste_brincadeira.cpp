// Teste da brincadeira: dois toys de mentira se combinando pelo rádio, e um PNG da coreografia.
#include <cstdio>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

#include "animador.h"
#include "bolha.h"
#include "brincadeira.h"
#include "comum.h"
#include "desenho.h"
#include "pacote_teste.h"
#include "rosto.h"
#include "sorteio.h"

using namespace encontros;
using Fase = Brincadeira::Fase;

namespace {
int falhas = 0;
void confere(bool ok, const char* o_que) {
    std::printf("  %-6s %s\n", ok ? "OK" : "FALHOU", o_que);
    if (!ok) falhas++;
}

struct Par {
    Brincadeira a, b;  // a conduz
    double t = 0, prox = 0;
    int sinal = -30;
    bool pode_a = true, pode_b = true, radio = true;
    double maior_diferenca = 0;
    Par() { a.iniciar(10, 5), b.iniciar(20, 6); }
    void andar(double s) {
        for (const double fim = t + s; t < fim; t += .033) {
            if (radio && t >= prox) {
                prox = t + .5;
                Cartao ca, cb;
                ca.dna = 1, cb.dna = 2;
                b.ouviu(10, ca, sinal, t), a.ouviu(20, cb, sinal, t);
            }
            a.passo(pode_a, t), b.passo(pode_b, t + .01);
            Recado r, l;
            uint8_t bytes[TAM_RECADO];
            if (a.mandar(r, t) && radio) escrever(r, bytes), ler(bytes, sizeof(bytes), l), b.recado(l, 10, sinal, t + .01);
            if (b.mandar(r, t) && radio) escrever(r, bytes), ler(bytes, sizeof(bytes), l), a.recado(l, 20, sinal, t + .01);
            if (a.fase() == Fase::Brincando && b.fase() == Fase::Brincando && a.tempo(t) > .5)
                maior_diferenca = std::fmax(maior_diferenca, std::fabs(a.tempo(t) - b.tempo(t)));
        }
    }
};
}  // namespace

int main(int argc, char** argv) {
    {
        Recado r, l;
        r.tipo = Recado::Tchau, r.jogo = Jogo::Danca, r.ms = 14321, r.para = 0x7EAC2147;
        uint8_t b[TAM_RECADO];
        escrever(r, b);
        Cartao c;
        confere(ler(b, sizeof(b), l) && l.ms == r.ms && l.para == r.para && l.tipo == r.tipo && l.jogo == r.jogo, "recado vai e volta");
        confere(!ler(b, sizeof(b), 7, c), "recado nao passa por cartao");
        escrever(c, b);
        confere(!ler(b, sizeof(b), l), "cartao nao passa por recado");
    }
    {
        Par p;
        p.andar(4);
        confere(p.a.fase() == Fase::Brincando && p.b.fase() == Fase::Brincando, "encostados: brincam");
        confere(p.a.jogo() == p.b.jogo(), "a mesma brincadeira nos dois");
        p.andar(10);
        confere(p.maior_diferenca < .06, "os dois no mesmo tempo");
        p.andar(5);
        confere(p.a.fase() == Fase::Cansado && p.b.fase() == Fase::Cansado && p.a.foi_ate_o_fim() && p.b.foi_ate_o_fim(), "acabou sozinha");
        p.andar(60);
        confere(p.a.fase() == Fase::Cansado, "continuam juntos: descansam");
        const Jogo antes = p.a.jogo();
        p.sinal = -70, p.andar(8);
        confere(p.a.fase() == Fase::Livre, "afastou: pode brincar de novo");
        p.sinal = -30, p.andar(9);
        confere(p.a.fase() == Fase::Brincando && p.b.fase() == Fase::Brincando && p.a.jogo() != antes, "encostou de novo: outra brincadeira");
        p.sinal = -70, p.andar(1.5);
        confere(p.a.fase() != Fase::Brincando && !p.a.foi_ate_o_fim() && !p.b.foi_ate_o_fim(), "afastou no meio: tchau");
    }
    {
        Par p;
        p.sinal = -45, p.andar(20);
        confere(p.a.fase() == Fase::Livre && p.b.fase() == Fase::Livre, "perto, mas nao encostados: nada");
        p.sinal = -30, p.pode_b = false, p.andar(20);
        confere(p.a.fase() != Fase::Cansado && !p.a.na_tela() && !p.b.na_tela(), "o outro ocupado: nada");
        p.pode_b = true, p.andar(8);
        confere(p.a.fase() == Fase::Brincando, "desocupou: brincam");
        p.pode_b = false, p.andar(.5);
        confere(p.a.fase() == Fase::Saindo || p.a.fase() == Fase::Cansado, "um saiu: o outro percebe na hora");
    }
    {
        Par p;
        p.andar(4), p.radio = false, p.andar(3);
        confere(!p.a.na_tela() && !p.b.na_tela(), "o radio sumiu: param");
        p.radio = true, p.andar(5);
        for (Jogo j : {Jogo::Danca, Jogo::Espelho}) {
            (j == Jogo::Danca ? p.a : p.b).pedir(j, p.t);
            p.andar(5);
            confere(p.a.fase() == Fase::Brincando && p.b.fase() == Fase::Brincando && p.a.jogo() == j && p.b.jogo() == j, "pedido de um dos dois vale para ambos");
            p.andar(20);
        }
    }
    bool poses = true;
    // PNG: uma linha por brincadeira e por toy, 8 instantes.
    constexpr int L = 206, COL = 8, LIN = 8;
    const char* CODIGOS[] = {"AB-1ACB-E733-2", "AB-EDDB-B3CA-8"};
    std::unique_ptr<nebulosa::Nascido> n[2] = {std::make_unique<nebulosa::Nascido>(), std::make_unique<nebulosa::Nascido>()};
    for (int i = 0; i < 2; i++)
        if (nebulosa::nascer(pacote_teste::PACOTE, CODIGOS[i], 0, 0, *n[i])) return 1;
    std::vector<uint8_t> rgb(L * COL * L * LIN * 3), mem(desenho::Quadro::bytes_necessarios(L, L));
    std::vector<uint16_t> q(L * L), f(L * L);
    auto cena = std::make_unique<nebulosa::Cena>();
    const auto rosto = [&](int quem, const Instante::Ator& ator, int lado, uint16_t* px) {
        nebulosa::Animador an(n[quem]->b, 1);
        const int pose = an.achar_pose(ator.pose);
        poses = poses && pose >= 0;
        an.escolher_pose(pose);
        an.olhar_para(ator.ox, ator.oy, 9);
        for (int i = 0; i < 90; i++) an.passo(1 / 60.f);
        an.montar(*cena);
        desenho::Quadro d(lado, lado, mem.data());
        d.definir_escala(float(lado) / 412);
        d.limpar(cena->fundo);
        desenho::desenhar_lista(d, cena->lista());
        d.para_rgb565(px);
    };
    for (int l = 0; l < LIN; l++)
        for (int c = 0; c < COL; c++) {
            static const double T[4][COL] = {{.3, 1.2, 2.5, 3.5, 4.6, 6, 8.6, -.4}, {.5, 1.2, 3.8, 5.8, 7.8, 9.8, 11.8, -.4},
                                             {.3, .7, 2, 3, 4, 6, 8, -.6}, {2, 3.3, 3.6, 4.1, 6, 11.4, 12.2, -.4}};
            const double t = T[l / 2][c];
            const bool conduz = l % 2 == 0;
            const Instante x = instante(Jogo(l / 2), t < 0 ? 15 : t, conduz, t < 0 ? -t : -1);
            const int eu = conduz ? 0 : 1, fundo = x.amigo_no_fundo ? 1 - eu : eu;
            rosto(fundo, x.amigo_no_fundo ? x.amigo : x.eu, L, q.data());
            const int lado = int(x.d / 2);
            rosto(1 - fundo, x.amigo_no_fundo ? x.eu : x.amigo, lado, f.data());
            telas::bolha(q.data(), L, f.data(), lado, int(x.x / 2), int(x.y / 2), 2.5f);
            for (int i = 0; i < L * L; i++) {
                const int px = i % L - L / 2, py = i / L - L / 2;
                const uint16_t v = px * px + py * py < L * L / 4 ? uint16_t(q[i] << 8 | q[i] >> 8) : uint16_t(0);
                uint8_t* s = &rgb[((l * L + i / L) * L * COL + c * L + i % L) * 3];
                s[0] = uint8_t((v >> 11) << 3), s[1] = uint8_t((v >> 5 & 63) << 2), s[2] = uint8_t((v & 31) << 3);
            }
        }
    confere(poses, "todas as poses existem");
    teste::preparar_crc();
    teste::salvar_png(std::string(argc > 1 ? argv[1] : ".") + "/saida/brincadeira.png", rgb.data(), L * COL, L * LIN);
    std::printf(falhas ? "RESULTADO: FALHOU (%d)\n" : "RESULTADO: PASSOU\n", falhas);
    return falhas ? 1 : 0;
}
