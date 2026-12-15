// Teste do movimento no PC (etapa 7).
//  1. Gestos: movimentos de mentira (100 leituras por segundo, com um pouco de ruído) passados pelo
//     Movimento de verdade: parado, inclinar, caminhar, correr, sacudir, batidinha, queda e virar.
//     Caminhar e correr não podem virar gesto nenhum.
//  2. Eixos: o `calibrar` acha o jeito que o sensor está montado.
//  3. Comportamento: queda = susto; virado = confuso, sem mexer no som.
//  4. Física do rosto (a do editor): soltos com gravidade, caem e ficam dentro da moldura; presos
//     de novo, voltam ao lugar. Um tranco para a direita deixa os olhos para trás (esquerda).
#include <cmath>
#include <cstdio>
#include <functional>
#include <string>
#include <vector>

#include "animador.h"
#include "bichinho_teste.h"
#include "comportamento.h"
#include "fisica.h"
#include "movimento.h"

namespace {

using movimento::Amostra;
using movimento::Gesto;
using movimento::Movimento;

const nebulosa::Bichinho& B = bichinho_teste::BICHINHO;
constexpr double PI = 3.14159265358979;
constexpr double DT = .01;  // 100 leituras por segundo

int falhas = 0;
void confere(bool ok, const char* o_que, const std::string& detalhe = "") {
    std::printf("  %-6s %s%s%s\n", ok ? "OK" : "FALHOU", o_que, detalhe.empty() ? "" : "  -> ", detalhe.c_str());
    if (!ok) falhas++;
}
std::string fmt(const char* f, double a = 0, double b = 0, double c = 0) {
    char t[160];
    std::snprintf(t, sizeof(t), f, a, b, c);
    return t;
}

uint32_t semente = 12345;
float ruido() {  // -0,02 a 0,02 g
    semente = semente * 1664525u + 1013904223u;
    return (float(semente >> 8) / 16777216.f - .5f) * .04f;
}

// Roda `segundos` de movimento: `a(t)` dá a aceleração (sem ruído) no tempo t desde o começo.
struct Rodada {
    Movimento m;
    double agora = 0;
    std::vector<Gesto> gestos;
    std::vector<double> quando;
    void rodar(double segundos, const std::function<void(double, float*)>& a,
               const std::function<void(double)>& depois = nullptr) {
        const double t0 = agora;
        for (double t = 0; t < segundos; t += DT) {
            float v[3];
            a(t, v);
            agora = t0 + t;
            const Gesto g = m.amostra({v[0] + ruido(), v[1] + ruido(), v[2] + ruido(), 0, 0, 0}, agora);
            if (g != Gesto::Nada) {
                gestos.push_back(g);
                quando.push_back(t);
            }
            if (depois) depois(t);
        }
        agora = t0 + segundos;
    }
    int contar(Gesto g) const {
        int n = 0;
        for (Gesto x : gestos) n += x == g;
        return n;
    }
    std::string lista() const {
        std::string s;
        for (size_t i = 0; i < gestos.size(); i++) s += std::string(movimento::nome(gestos[i])) + fmt(" em %.2f s; ", quando[i]);
        return s.empty() ? "nenhum" : s;
    }
};

void em_pe(double, float* v) { v[0] = 0, v[1] = 1, v[2] = 0; }

void testar_gestos() {
    std::printf("1. Gestos\n");
    {
        Rodada r;
        r.rodar(5, em_pe);
        confere(r.gestos.empty(), "parado em pe: nenhum gesto", r.lista());
        confere(std::fabs(r.m.olhar_x()) < .1f && std::fabs(r.m.olhar_y()) < .1f, "parado: olhos no meio",
                fmt("%.2f %.2f", r.m.olhar_x(), r.m.olhar_y()));
    }
    {
        Rodada r;
        r.rodar(3, em_pe);
        float maior = 0;
        // inclina 30 graus para a direita em 0,3 s (o lado direito desce) e fica assim
        auto inclinado = [](double t, float* v) {
            const double ang = 30 * PI / 180 * std::fmin(t / .3, 1.);
            v[0] = float(-std::sin(ang)), v[1] = float(std::cos(ang)), v[2] = 0;
        };
        r.rodar(1, inclinado, [&](double) { maior = std::fmax(maior, r.m.olhar_x()); });
        confere(maior > .6f, "inclinar para a direita: olhos escorregam para a direita", fmt("olhar x %.2f", maior));
        r.rodar(9, [&](double t, float* v) { inclinado(t + 1, v); });
        confere(r.m.olhar_x() > .5f, "em pe, inclinado 9 s: os olhos continuam para a direita",
                fmt("olhar x %.2f", r.m.olhar_x()));
        confere(r.m.inclinacao()[0] < -.4f, "em pe, inclinado: a inclinacao fica", fmt("x %.2f", r.m.inclinacao()[0]));
        confere(r.gestos.empty(), "inclinar: nenhum gesto", r.lista());
        r.rodar(3, em_pe);
        confere(std::fabs(r.m.olhar_x()) < .1f, "endireitou: olhos voltam ao meio", fmt("olhar x %.2f", r.m.olhar_x()));
    }
    {
        Rodada r;
        auto deitado = [](double, float* v) { v[0] = 0, v[1] = 0, v[2] = 1; };
        r.rodar(3, deitado);
        confere(std::fabs(r.m.olhar_x()) < .1f && std::fabs(r.m.olhar_y()) < .1f, "deitado parado: olhos no meio",
                fmt("%.2f %.2f", r.m.olhar_x(), r.m.olhar_y()));
        // deitado, inclina 20 graus para a direita e fica
        auto inclinado = [](double t, float* v) {
            const double ang = 20 * PI / 180 * std::fmin(t / .3, 1.);
            v[0] = float(-std::sin(ang)), v[1] = 0, v[2] = float(std::cos(ang));
        };
        r.rodar(3, inclinado);
        confere(r.m.olhar_x() > .3f, "deitado, inclinou: os olhos vao para a direita", fmt("olhar x %.2f", r.m.olhar_x()));
        r.rodar(60, [&](double t, float* v) { inclinado(t + 3, v); });
        confere(std::fabs(r.m.olhar_x()) < .1f, "deitado inclinado 1 min: acostuma, olhos no meio",
                fmt("olhar x %.2f", r.m.olhar_x()));
    }
    {
        Rodada r;
        r.rodar(2, em_pe);
        // caminhar: 2 passos por segundo, sobe e desce 0,6 g, balança 0,25 g para o lado
        r.rodar(30, [](double t, float* v) {
            const double p = std::fmod(t * 2, 1.);
            v[0] = float(.25 * std::sin(2 * PI * t));
            v[1] = float(1 + .6 * std::exp(-std::pow((p - .2) / .06, 2)) - .1);
            v[2] = float(.15 * std::sin(4 * PI * t));
        });
        confere(r.gestos.empty(), "caminhar 30 s (no bolso ou na mao): nenhum gesto", r.lista());
    }
    {
        Rodada r;
        r.rodar(2, em_pe);
        // correr: 3 passos por segundo, impacto de 1,7 g além do peso
        r.rodar(30, [](double t, float* v) {
            const double p = std::fmod(t * 3, 1.);
            v[0] = float(.4 * std::sin(3 * PI * t));
            v[1] = float(1 + 1.7 * std::exp(-std::pow((p - .15) / .04, 2)) - .2);
            v[2] = float(.3 * std::sin(6 * PI * t));
        });
        confere(r.gestos.empty(), "correr 30 s: nenhum gesto", r.lista());
    }
    {
        Rodada r;
        r.rodar(2, em_pe);
        // sacudir de lado: 4 vezes por segundo, 3 g, por 3 s
        r.rodar(3, [](double t, float* v) { v[0] = float(3 * std::sin(2 * PI * 4 * t)), v[1] = 1, v[2] = 0; });
        r.rodar(2, em_pe);
        confere(r.contar(Gesto::Sacudiu) >= 2 && r.contar(Gesto::Sacudiu) == int(r.gestos.size()), "sacudir 3 s: tonto, e continuar estica", r.lista());
        confere(!r.quando.empty() && r.quando[0] < 1.5, "sacudir: percebe em menos de 1,5 s",
                fmt("%.2f s", r.quando.empty() ? 99 : r.quando[0]));
    }
    // trancos de 60 ms, um a cada 0,5 s: `g` para os lados, trocando o sentido ou não
    const auto trancos = [](float g, bool troca) {
        Rodada r;
        r.rodar(2, em_pe);
        r.rodar(1.2, [=](double t, float* v) {
            em_pe(t, v);
            const int k = int(t / .5);
            if (t - k * .5 < .06) v[0] = troca && k % 2 ? -g : g;
        });
        r.rodar(1, em_pe);
        return r;
    };
    confere(trancos(2.6f, true).contar(Gesto::Sacudiu) == 1, "3 trancos de 2,6 g em 1,2 s, para la e para ca: tonto");
    confere(trancos(2.6f, false).contar(Gesto::Sacudiu) == 0, "os mesmos trancos, sempre para o mesmo lado: nada");
    confere(trancos(2.2f, true).contar(Gesto::Sacudiu) == 0, "trancos de 2,2 g: nada");
    {
        Rodada r;
        auto bruco = [](double, float* v) { v[0] = v[1] = 0, v[2] = -1; };
        r.rodar(2, em_pe);
        r.rodar(1.5, bruco);
        confere(!r.m.tela_para_baixo(), "tela para baixo 1,5 s: ainda acesa");
        r.rodar(2, bruco);
        confere(r.m.tela_para_baixo() && r.gestos.empty(), "tela para baixo 3,5 s: apaga", r.lista());
        r.rodar(1, em_pe);
        confere(!r.m.tela_para_baixo(), "desvirou: acende");
        r.rodar(6, [](double t, float* v) {
            v[0] = float(.12 * std::sin(2 * PI * 2 * t)), v[1] = float(.1 * std::sin(2 * PI * 3 * t)), v[2] = -1;
        });
        confere(!r.m.tela_para_baixo(), "na mao, olhando deitado na cama: nao apaga");
    }
    {
        // LEVANTOU: de uma posição abaixada até a frente do rosto (45 graus deitado), em `dura` s
        const auto levantar = [](float x, float y, float z, double dura) {
            Rodada r;
            r.rodar(2, [=](double, float* v) { v[0] = x, v[1] = y, v[2] = z; });
            r.rodar(dura + 2, [=](double t, float* v) {
                const float k = float(std::fmin(t / dura, 1.));
                v[0] = x * (1 - k), v[1] = y + (.75f - y) * k, v[2] = z + (.66f - z) * k + (k < 1 ? .3f : 0);
            });
            return r;
        };
        for (const auto& c : {std::vector<float>{0, -1, 0}, {1, 0, 0}, {-1, 0, 0}, {0, 0, -1}}) {
            const Rodada r = levantar(c[0], c[1], c[2], .6);
            confere(r.contar(Gesto::Levantou) == 1, "levantar em 0,6 s: ve a hora", r.lista());
        }
        {
            Rodada m;
            m.rodar(2, [](double, float* v) { v[0] = 0, v[1] = 0, v[2] = -1; });
            m.rodar(3, [](double, float* v) { v[0] = .88f, v[1] = .45f, v[2] = .1f; });
            m.rodar(2, em_pe);
            confere(m.contar(Gesto::Levantou) == 0, "parou 3 s no meio do caminho: nada", m.lista());
        }
        confere(levantar(0, 0, 1, .6).contar(Gesto::Levantou) == 0, "pegar da mesa, tela para cima: nada");
        Rodada r;
        // andar 1 min com o braco para baixo, balancando 25 graus, com o baque dos passos
        for (const float lado : {0.f, 1.f})
            r.rodar(60, [=](double t, float* v) {
                const double ang = 25 * PI / 180 * std::sin(2 * PI * t), p = std::fmod(t * 2, 1.);
                const float g = float(1 + .6 * std::exp(-std::pow((p - .2) / .06, 2)) - .1);
                v[0] = float(lado * g * std::cos(ang)), v[1] = float((lado - 1) * g * std::cos(ang));
                v[2] = float(g * std::sin(ang));
            });
        confere(r.contar(Gesto::Levantou) == 0, "andar 2 min com o braco para baixo: nao mostra a hora", r.lista());
    }
    {
        // CHACOALHANDO (soltar as peças do rosto): só no vai e volta
        Rodada r;
        r.rodar(2, em_pe);
        bool soltou = false;
        // inclina 90 graus para a direita bem rápido (0,15 s), fica, e volta
        auto rapido = [](double t, float* v) {
            const double ang = PI / 2 * std::fmin(t / .15, 1.);
            v[0] = float(-std::sin(ang)), v[1] = float(std::cos(ang)), v[2] = 0;
        };
        r.rodar(2, rapido, [&](double) { soltou |= r.m.chacoalhando(); });
        r.rodar(2, [&](double t, float* v) { rapido(.15 - std::fmin(t, .15), v); }, [&](double) { soltou |= r.m.chacoalhando(); });
        confere(!soltou, "inclinar rapido (90 graus) e voltar: nao solta o rosto");
        // um empurrao so (vai e para)
        r.rodar(1, [](double t, float* v) {
            em_pe(t, v);
            if (t < .1) v[0] = 1.2f; else if (t < .2) v[0] = -1.2f;
        }, [&](double) { soltou |= r.m.chacoalhando(); });
        confere(!soltou, "um empurrao so (vai e para): nao solta");
        // caminhar 10 s
        r.rodar(10, [](double t, float* v) {
            const double p = std::fmod(t * 2, 1.);
            v[0] = float(.25 * std::sin(2 * PI * t));
            v[1] = float(1 + .6 * std::exp(-std::pow((p - .2) / .06, 2)) - .1);
            v[2] = float(.15 * std::sin(4 * PI * t));
        }, [&](double) { soltou |= r.m.chacoalhando(); });
        confere(!soltou, "caminhar: nao solta");
        // chacoalhar de leve: 3 vezes por segundo, 1,2 g, por 1,5 s
        double comecou = -1;
        r.rodar(1.5, [](double t, float* v) { v[0] = float(1.2 * std::sin(2 * PI * 3 * t)), v[1] = 1, v[2] = 0; },
                [&](double t) {
                    if (comecou < 0 && r.m.chacoalhando()) comecou = t;
                });
        confere(comecou >= 0 && comecou < .8, "chacoalhar (vai e volta): solta em menos de 0,8 s",
                fmt("%.2f s", comecou));
        r.rodar(.5, em_pe);
        confere(!r.m.chacoalhando(), "parou de chacoalhar: em 0,5 s prende de novo");
    }
    {
        Rodada r;
        r.rodar(2, em_pe);
        // batidinha: um tranco de 1,5 g em 30 ms, na frente da tela
        r.rodar(1, [](double t, float* v) {
            em_pe(t, v);
            if (t >= .1 && t < .13) v[2] = -1.5f;
        });
        confere(r.contar(Gesto::Batida) == 1 && r.gestos.size() == 1, "batidinha: uma batida", r.lista());
        // duas batidinhas seguidas também contam (uma de cada vez)
        r.rodar(1, [](double t, float* v) {
            em_pe(t, v);
            if (t >= .1 && t < .13) v[2] = -1.5f;
        });
        confere(r.contar(Gesto::Batida) == 2, "outra batidinha 1 s depois: outra batida", r.lista());
    }
    {
        Rodada r;
        r.rodar(2, em_pe);
        // leituras quebradas isoladas (mau contato): uma de 7 g, uma de 0 g, a cada 0,5 s
        r.rodar(10, [](double t, float* v) {
            em_pe(t, v);
            const int k = int(std::lround(t * 100)) % 50;
            if (k == 10) v[2] = 7;
            if (k == 30) v[0] = v[1] = v[2] = 0;
        });
        confere(r.gestos.empty(), "leituras quebradas isoladas: nenhum gesto", r.lista());
    }
    {
        Rodada r;
        r.rodar(2, em_pe);
        // queda de 40 cm (~0,3 s sem peso), bate na mesa (4 g) e fica deitado
        r.rodar(2, [](double t, float* v) {
            if (t < .3)
                v[0] = 0, v[1] = .05f, v[2] = 0;
            else if (t < .33)
                v[0] = .5f, v[1] = 4, v[2] = 1;
            else
                v[0] = 0, v[1] = 0, v[2] = 1;
        });
        confere(r.contar(Gesto::Caiu) == 1 && r.gestos.size() == 1, "queda: caiu uma vez (o baque nao vira batida)", r.lista());
        confere(!r.quando.empty() && r.quando[0] < .15, "queda: percebe antes de bater (em menos de 0,15 s)",
                fmt("%.2f s", r.quando.empty() ? 99 : r.quando[0]));
        // jogar para cima e pegar (0,2 s no ar) também é "caiu": ele se assusta
    }
    {
        Rodada r;
        r.rodar(2, em_pe);
        r.rodar(.8, [](double, float* v) { v[0] = 0, v[1] = -1, v[2] = 0; });
        confere(r.gestos.empty(), "de cabeca para baixo 0,8 s: ainda nada", r.lista());
        r.rodar(3, [](double, float* v) { v[0] = 0, v[1] = -1, v[2] = 0; });
        confere(r.contar(Gesto::Virou) == 1 && r.gestos.size() == 1, "de cabeca para baixo: virou uma vez so", r.lista());
        confere(r.m.de_cabeca_para_baixo(), "continua sabendo que esta virado");
        confere(std::fabs(r.m.olhar_y()) < .1f, "virado: os olhos ficam no meio", fmt("%.2f", r.m.olhar_y()));
        r.rodar(2, em_pe);
        r.rodar(3, [](double, float* v) { v[0] = 0, v[1] = -1, v[2] = 0; });
        confere(r.contar(Gesto::Virou) == 2, "desvira e vira de novo: virou de novo", r.lista());
    }
}

void testar_eixos() {
    std::printf("2. Eixos (calibrar)\n");
    movimento::Eixos e;
    // sensor montado de lado: a tela y é o -x do sensor, a tela z é o +z do sensor
    const float pe[3] = {-.98f, .05f, .03f}, deitado[3] = {.02f, -.04f, 1.01f};
    const bool ok = movimento::calcular_eixos(pe, deitado, e);
    confere(ok && e.e[0] == 2 && e.e[1] == -1 && e.e[2] == 3, "acha os eixos {2, -1, 3}",
            fmt("{%.0f, %.0f, %.0f}", e.e[0], e.e[1], e.e[2]));
    const Amostra t = movimento::na_tela({-1, 0, 0, 0, 0, 0}, e);
    confere(std::fabs(t.ay - 1) < 1e-6f && std::fabs(t.ax) < 1e-6f, "em pe, na tela le y = +1");
    const float mexeu[3] = {.5f, .5f, .3f};
    confere(!movimento::calcular_eixos(mexeu, deitado, e), "medida tremida: recusa");
    confere(!movimento::calcular_eixos(deitado, deitado, e), "o mesmo eixo duas vezes: recusa");
}

int sons_tocados = 0;
void tocou(sons::Som) { sons_tocados++; }

void testar_comportamento() {
    std::printf("3. Comportamento\n");
    nebulosa::Animador anim(B, 3);
    comportamento::Comportamento c(anim, B, nullptr, 5);
    c.ao_tocar(tocou);
    double agora = 10;
    c.passo(agora);
    c.evento(comportamento::Evento::Queda, agora);
    c.passo(agora);
    confere(std::string(B.poses[anim.pose()].id) == "assustado", "queda: assustado", B.poses[anim.pose()].id);
    confere(sons_tocados == 1, "queda: toca o susto");
    agora += 5;
    c.evento(comportamento::Evento::Virado, agora);
    c.passo(agora);
    confere(!c.silencioso(), "virado: nao mexe no som");
    confere(std::string(B.poses[anim.pose()].id) == "curioso", "virado: confuso (pose curioso)", B.poses[anim.pose()].id);
    agora += 5;
    sons_tocados = 0;
    c.silenciar(true);
    c.evento(comportamento::Evento::Barulho, agora);
    confere(sons_tocados == 0, "silencioso: reage ao barulho sem som");
    c.silenciar(false);
    c.evento(comportamento::Evento::Barulho, agora + 5);
    confere(sons_tocados == 1, "silencioso desligado: som de volta");
}

void testar_fisica() {
    std::printf("4. Fisica do rosto\n");
    using nebulosa::Fisica;
    Fisica f(B);
    const float* v = B.base;
    auto rodar = [&](double segundos, float gx, float gy, float ax, float ay, bool livre, float& t, float ix = 0,
                     float iy = 0) {
        for (double s = 0; s < segundos; s += 1 / 90.0) {
            f.sentir(gx, gy, ax, ay, livre, ix, iy);
            f.passo(1 / 90.f, v, t);
            t += 1 / 90.f;
        }
    };
    float t = 0;
    rodar(1, 0, Fisica::GRAV, 0, 0, false, t);
    confere(f.em_repouso(), "presos e parados: tudo no lugar");
    rodar(3, 0, Fisica::GRAV, 0, 0, true, t);
    const auto& e = f.estado();
    const float yl = v[nebulosa::EYE_Y] + e.L.y, xl = -v[nebulosa::EYE_GAP] / 2 + e.L.x;
    const float ym = v[nebulosa::MOUTH_Y] + e.M.y;
    confere(e.L.y > 20 && e.R.y > 20 && e.M.y > 20, "gravidade ligada: olhos e boca caem",
            fmt("olho %.0f, boca %.0f (unidades)", e.L.y, e.M.y));
    const float rl = std::fmax(v[nebulosa::EYE_W], v[nebulosa::EYE_H]) * .9f;
    confere(std::hypot(xl, yl) <= Fisica::BORDA - rl + 1, "o olho fica dentro da moldura",
            fmt("distancia %.0f de no maximo %.0f", std::hypot(xl, yl), Fisica::BORDA - rl));
    confere(ym < Fisica::BORDA, "a boca fica dentro da moldura", fmt("%.0f", ym));
    rodar(4, 0, Fisica::GRAV, 0, 0, false, t);
    confere(f.em_repouso(), "presos de novo: voltam ao lugar em 4 s",
            fmt("olho %.1f %.1f", e.L.x, e.L.y));
    rodar(.15, 0, 0, 3000, 0, false, t);
    confere(e.L.x < -1 && e.pL[0] < -1, "tranco para a direita: olhos e pupilas ficam para tras",
            fmt("olho %.1f, pupila %.1f", e.L.x, e.pL[0]));
    rodar(4, 0, Fisica::GRAV, 0, 0, false, t);
    // inclinado 30 graus para a direita, preso: o rosto pesa para a direita e fica la
    rodar(3, 0, Fisica::GRAV, 0, 0, false, t, .5f * Fisica::GRAV * 3, -.13f * Fisica::GRAV * 3);
    confere(e.L.x > 8 && e.M.x > 8 && e.pL[0] > 3, "inclinado: olhos, boca e pupilas pesam para o lado de baixo",
            fmt("olho %.1f, boca %.1f, pupila %.1f", e.L.x, e.M.x, e.pL[0]));
    const float x_antes = e.L.x;
    rodar(3, 0, Fisica::GRAV, 0, 0, false, t, .5f * Fisica::GRAV * 3, -.13f * Fisica::GRAV * 3);
    confere(std::fabs(e.L.x - x_antes) < 1, "inclinado parado: fica la (nao balanca)", fmt("%.1f -> %.1f", x_antes, e.L.x));
    rodar(4, 0, Fisica::GRAV, 0, 0, false, t);
    confere(f.em_repouso(), "endireitou: tudo volta ao lugar");
}

}  // namespace

int main() {
    testar_gestos();
    testar_eixos();
    testar_comportamento();
    testar_fisica();
    std::printf("%s (%d falhas)\n", falhas ? "FALHOU" : "PASSOU", falhas);
    return falhas ? 1 : 0;
}
