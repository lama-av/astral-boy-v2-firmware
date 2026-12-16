// Teste da jornada no PC: as metas, o lugar no mapa e o contador de passos com movimentos de mentira.
#include <cmath>
#include <cstdio>
#include <cstring>
#include <functional>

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
