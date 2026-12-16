// Teste da jornada no PC: as metas, o lugar no mapa e o contador de passos com movimentos de mentira.
#include <cmath>
#include <cstdio>
#include <cstring>
#include <functional>

#include "cristais.h"
#include "jornada.h"
#include "passos.h"

namespace {
using namespace jornada;
int falhas = 0;
void conferir(bool ok, const char* o_que) {
    if (!ok) falhas++;
    std::printf("  %-6s %s\n", ok ? "OK" : "FALHOU", o_que);
}
constexpr double PI = 3.14159265358979;

// Roda `f(t)` (aceleração em g) por `s` segundos, com um pouco de ruído.
uint32_t contar(double s, const std::function<void(double, float*)>& f) {
    Passos p;
    uint32_t r = 12345;
    const auto ruido = [&] { return (float((r = r * 1664525u + 1013904223u) >> 16) / 65535.f - .5f) * .04f; };
    for (double t = 0; t < s; t += .01) {
        float a[3] = {0, 1, 0};
        f(t, a);
        p.amostra(a[0] + ruido(), a[1] + ruido(), a[2] + ruido(), t);
    }
    return p.total();
}
bool perto(uint32_t v, double alvo) { return std::fabs(v - alvo) <= alvo * .05 + 2; }
}  // namespace

int main() {
    std::printf("metas\n");
    const int n = fases();
    conferir(meta(0) == 10 && meta(n - 1) == 10000, "a fase 1.1 pede 10 passos e a ultima, 10 mil");
    bool sobe = true, mapa = true;
    for (int i = 1; i < n; i++) sobe &= meta(i) >= meta(i - 1);
    conferir(sobe, "as metas nunca diminuem");
    for (int s = 0; s < SIGNOS; s++) {
        const Signo& g = signo(s);
        uint32_t soma = 0;
        int f = 0;
        for (int k = 0; k < s; k++) f += signo(k).n;
        for (int e = 0; e < g.n; e++) {
            mapa &= g.estrelas[e].de < e && (g.estrelas[e].de >= 0) == (e > 0) && g.estrelas[e].x <= 100 && g.estrelas[e].y <= 100;
            soma += meta(f + e);
        }
        std::printf("    %2d. %-12s %2d fases, %6u passos\n", s + 1, g.nome, g.n, soma);
        for (const char* c = g.simbolo; *c; c++) mapa &= std::strchr("0123456789abcq ", *c) != nullptr;
    }
    std::printf("    total: %d fases, %u passos\n", n, passos_de_tudo());
    conferir(mapa, "toda estrela vem de uma anterior e cabe no desenho");

    std::printf("lugar\n");
    Lugar l = onde(0);
    conferir(l.signo == 0 && l.estrela == 0 && l.meta == 10 && l.andou == 0, "comeca em Aries, fase 1");
    l = onde(9);
    conferir(l.estrela == 0 && l.andou == 9, "9 passos: falta 1");
    l = onde(10);
    conferir(l.estrela == 1 && l.andou == 0 && alcancadas(l, 0) == 1, "10 passos: primeira estrela");
    bool anda = true;
    Lugar a = onde(0);
    for (uint32_t p = 1; p <= passos_de_tudo(); p += 7) {
        const Lugar b = onde(p);
        anda &= b.fase >= a.fase && (b.fase > a.fase || b.andou > a.andou) && (b.acabou() || b.andou < b.meta);
        a = b;
    }
    conferir(anda, "andando, nunca volta");
    conferir(!onde(passos_de_tudo() - 1).acabou() && onde(passos_de_tudo()).acabou() && onde(0xFFFFFFFF).acabou() &&
             alcancadas(onde(passos_de_tudo()), 11) == signo(11).n, "depois da ultima estrela, acabou");

    std::printf("cristais\n");
    {
        conferir(cristal(0).fase == 0 && cristal(0).pede == 30 && cristal(0).tipo == Essencia::Comum, "a fase 1.1 da o primeiro, que pede 30 passos");
        int tipos[3] = {};
        uint32_t soma = 0;
        for (int i = 0; i < CRISTAIS; i++) tipos[int(cristal(i).tipo)]++, soma += cristal(i).pede;
        std::printf("    %d comuns, %d raros, %d lendarios; pedem %u passos no total\n", tipos[0], tipos[1], tipos[2], soma);
        conferir(tipos[0] == 12 && tipos[1] == 12 && tipos[2] == 11, "12 comuns, 12 raros e 11 lendarios");
        conferir(ganhos(9) == 0 && ganhos(10) == 1 && ganhos(passos_de_tudo()) == CRISTAIS, "o primeiro aos 10 passos, todos no fim");
        Cristais c;
        c.andar(25, 0);
        conferir(c.centro(25) == 0 && c.carga(0) == 15, "25 passos: 10 ganham o cristal, 15 ja enchem");
        c.andar(20, 25);
        conferir(c.cheio(0) && c.enchendo(45) == 1 && c.carga(1) == 5, "cheio: os passos que sobram vao para o proximo");
        c.escolher(2), c.andar(5, 45);
        conferir(c.centro(50) == 2 && c.carga(2) == 5 && c.carga(1) == 5, "trocar qual enche nao perde a carga do outro");
        c.abriu(0);
        int q[NA_TELA];
        conferir(c.lista(50, q) == 2 && q[0] == 1 && q[1] == 2, "o aberto sai da mao");
        Cristais d, e;
        d.andar(50000, 0);
        for (uint32_t p = 0; p < 50000; p += 10) e.andar(10, p);
        bool igual = true;
        for (int i = 0; i < CRISTAIS; i++) igual &= d.carga(i) == e.carga(i);
        conferir(igual, "de uma vez ou aos poucos: da no mesmo");
        conferir(d.lista(50000, q) == NA_TELA && d.esperando(50000) == ganhos(50000) - NA_TELA, "com 9 na mao, os outros esperam");
        // Alguém que anda 5 mil por dia e abre tudo à noite: a fila não pode crescer sem fim.
        Cristais f;
        int maior = 0, nasceram = 0, dia = 0;
        for (uint32_t p = 0; nasceram < CRISTAIS && dia < 200; p += 5000, dia++) {
            f.andar(5000, p);
            for (bool abriu = true; abriu;) {
                abriu = false;
                for (int i = 0, n2 = f.lista(p + 5000, q); i < n2; i++)
                    if (f.cheio(q[i])) f.abriu(q[i]), nasceram++, abriu = true;
            }
            const int na_mao = f.lista(p + 5000, q) + f.esperando(p + 5000);
            if (na_mao > maior) maior = na_mao;
            if (dia < 5) std::printf("    dia %d: %d nasceram, %d na mao\n", dia + 1, nasceram, na_mao);
        }
        std::printf("    5 mil por dia: os %d em %d dias, no maximo %d na mao\n", nasceram, dia, maior);
        conferir(nasceram == CRISTAIS && dia < 60, "todos despertam");
        f.guardado().segredo = 7, f.limpar();
        conferir(f.guardado().segredo == 7 && f.carga(0) == 0 && f.centro(10) == 0, "limpar recomeca com o mesmo segredo");
    }

    std::printf("passos\n");
    const auto andar = [](double hz, float forte) {
        return [=](double t, float* a) {
            const double f = 2 * PI * hz * t;
            const float v = forte * float(std::sin(f) + .4 * std::sin(2 * f + .7));
            a[1] = 1 + v, a[0] = .3f * forte * float(std::sin(f / 2));
        };
    };
    uint32_t v;
    char t[120];
    const auto dizer = [&](const char* o_que) { std::snprintf(t, sizeof(t), "%s (contou %u)", o_que, v); return t; };
    v = contar(60, andar(1.8, .25f)), conferir(perto(v, 108), dizer("1 min andando, 108 passos"));
    v = contar(60, andar(1.2, .13f)), conferir(perto(v, 72), dizer("1 min devagar, 72 passos"));
    v = contar(60, andar(2.8, 1.f)), conferir(perto(v, 168), dizer("1 min correndo, 168 passos"));
    v = contar(6, andar(1.8, .25f)), conferir(v >= 9 && v <= 11, dizer("so 10 passos: contam os 10"));
    v = contar(60, [&](double s, float* a) {
        float b[3] = {0, 1, 0};
        andar(1.8, .25f)(s, b);
        a[0] = b[2], a[1] = -.6f * b[1], a[2] = .8f * b[1];
    });
    conferir(perto(v, 108), dizer("torto no bolso: igual"));
    v = contar(600, [](double, float*) {}), conferir(v == 0, dizer("parado na mesa"));
    v = contar(60, [](double s, float* a) { a[0] = 1.5f * float(std::sin(2 * PI * 5 * s)); });
    conferir(v == 0, dizer("chacoalhar"));
    v = contar(60, [](double s, float* a) { a[1] = 1 + .3f * float(std::sin(2 * PI * 12 * s)); });
    conferir(v == 0, dizer("vibracao de carro"));
    v = contar(60, [](double s, float* a) { a[1] = std::fmod(s, 4.) < .1 ? 2.f : 1.f; });
    conferir(v == 0, dizer("batidinhas soltas"));
    v = contar(60, [](double s, float* a) { const double f = .6 * std::sin(2 * PI * .4 * s); a[0] = float(std::sin(f)), a[1] = float(std::cos(f)); });
    conferir(v == 0, dizer("inclinar para la e para ca"));
    std::printf("%s (%d falhas)\n", falhas ? "FALHOU" : "PASSOU", falhas);
    return falhas ? 1 : 0;
}
