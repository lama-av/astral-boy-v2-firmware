// Teste dos ouvidos e dos sons no PC (etapa 5).
//  1. Sons: duração, volume, fim em silêncio; grava cada um em saida\som_<nome>.wav para ouvir.
//  2. Ouvidos: sala quieta, palma, voz (palavras), a música da dança, uma batida a 120 por minuto e o
//     próprio som, feitos de mentira (16 000 amostras por segundo) e passados pelos ouvidos de
//     verdade, pedaço por pedaço de 10 ms.
//  3. Comportamento: o susto toca o "Iiih!", a música faz dançar no ritmo e para depois.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstdio>
#include <string>
#include <vector>

#include "animador.h"
#include "bichinho_teste.h"
#include "comportamento.h"
#include "ouvidos.h"
#include "sons.h"

namespace {

using ouvidos::Ouvidos;
using ouvidos::Ouviu;
using sons::Som;

const nebulosa::Bichinho& B = bichinho_teste::BICHINHO;
constexpr double PI = 3.14159265358979;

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

void avisar(const char* t) { std::printf("      [ouvidos] %s\n", t); }
void avisar_bicho(const char* t) { std::printf("      [bicho] %s\n", t); }

bool grava_wav(const std::string& caminho, const std::vector<int16_t>& a, int taxa) {
    FILE* f = std::fopen(caminho.c_str(), "wb");
    if (!f) return false;
    auto u32 = [&](uint32_t v) { std::fwrite(&v, 4, 1, f); };
    auto u16 = [&](uint16_t v) { std::fwrite(&v, 2, 1, f); };
    const uint32_t dados = uint32_t(a.size() * 2);
    std::fwrite("RIFF", 1, 4, f);
    u32(36 + dados);
    std::fwrite("WAVEfmt ", 1, 8, f);
    u32(16);
    u16(1);
    u16(1);
    u32(taxa);
    u32(taxa * 2);
    u16(2);
    u16(16);
    std::fwrite("data", 1, 4, f);
    u32(dados);
    std::fwrite(a.data(), 2, a.size(), f);
    std::fclose(f);
    return true;
}

// ---------- som de mentira (16 000 por segundo) ----------
struct Ruido {
    uint32_t s = 12345;
    double operator()() {  // -1 a 1
        s ^= s << 13;
        s ^= s >> 17;
        s ^= s << 5;
        return (s >> 8) / 8388608.0 - 1.0;
    }
};

struct Sinal {
    std::vector<int16_t> a;
    Ruido r;
    double t() const { return double(a.size()) / Ouvidos::TAXA; }
    void add(double v) { a.push_back(int16_t(v > 32000 ? 32000 : (v < -32000 ? -32000 : v))); }
    void quieto(double seg, double nivel = 60) {  // sala quieta (com um desvio DC, como o microfone)
        const int n = int(seg * Ouvidos::TAXA);
        for (int i = 0; i < n; i++) add(300 + r() * nivel * 1.7);
    }
    void palma() {  // estalo de 30 ms que some rápido
        const int n = int(.03 * Ouvidos::TAXA);
        for (int i = 0; i < n; i++) add(300 + r() * 26000 * std::exp(-double(i) / Ouvidos::TAXA / .008));
    }
    void voz(double seg) {  // palavras de 2 a 5 sílabas emendadas, pausas de 150 a 450 ms, sem ritmo fixo
        const double fim = t() + seg;
        double fase = 0;
        while (t() < fim) {
            const int silabas = 2 + int((r() * .5 + .5) * 3.99);
            for (int k = 0; k < silabas; k++) {
                const double sil = .12 + (r() * .5 + .5) * .13;
                const double f0 = 170 + r() * 40;
                const int n = int(sil * Ouvidos::TAXA);
                for (int i = 0; i < n; i++) {
                    const double q = double(i) / n;
                    const double env = .35 + .65 * std::sin(PI * q);  // entre sílabas o volume cai, mas não some
                    fase += 2 * PI * f0 / Ouvidos::TAXA;
                    add(300 + (std::sin(fase) + .5 * std::sin(2 * fase) + .3 * std::sin(3 * fase)) * 7000 * env);
                }
            }
            quieto(.15 + (r() * .5 + .5) * .3);
        }
    }
    void danca() {  // a música da dança, do próprio sintetizador, captada a 16 000
        sons::Sintetizador s(Ouvidos::TAXA, 3);
        s.volume = .6f;
        s.tocar(Som::Danca);
        int16_t buf[160];
        while (s.tocando()) {
            const int n = s.gerar(buf, 160);
            for (int i = 0; i < n; i++) add(300 + buf[i] + r() * 60);
        }
    }
    void batida120(double seg) {  // fundo contínuo + bumbo a cada 0,5 s
        const int n = int(seg * Ouvidos::TAXA);
        double f1 = 0, fb = 0;
        for (int i = 0; i < n; i++) {
            const double tt = double(i) / Ouvidos::TAXA;
            const double tb = std::fmod(tt, .5);
            f1 += 2 * PI * 220 / Ouvidos::TAXA;
            fb += 2 * PI * (90 - 200 * tb) / Ouvidos::TAXA;
            double v = std::sin(f1) * 2500;
            if (tb < .15) v += std::sin(fb) * 14000 * (1 - tb / .15) * (1 - tb / .15);
            add(300 + v + r() * 60);
        }
    }
};

struct Ouvidoria {  // o que os ouvidos disseram, com o instante
    struct Item {
        Ouviu o;
        double t;
        float bpm;
        double batida;
    };
    std::vector<Item> itens;
    int conta(Ouviu o) const {
        int n = 0;
        for (auto& i : itens) n += i.o == o;
        return n;
    }
    const Item* primeiro(Ouviu o) const {
        for (auto& i : itens)
            if (i.o == o) return &i;
        return nullptr;
    }
};

// Passa o sinal pelos ouvidos (pedaços de 10 ms). `proprio_ate`: até esse instante, é o próprio som.
Ouvidoria escuta(Ouvidos& ouv, const Sinal& s, double t0 = 0, double proprio_de = -1, double proprio_ate = -1) {
    Ouvidoria r;
    for (size_t i = 0; i + Ouvidos::PEDACO <= s.a.size(); i += Ouvidos::PEDACO) {
        const double agora = t0 + double(i + Ouvidos::PEDACO) / Ouvidos::TAXA;
        const bool proprio = agora >= proprio_de && agora < proprio_ate;
        const Ouviu o = ouv.pedaco(&s.a[i], agora, proprio);
        if (o != Ouviu::Nada) r.itens.push_back({o, agora, ouv.bpm(), ouv.batida()});
    }
    return r;
}

// ---------- 1. sons ----------
void teste_sons(const std::string& saida) {
    std::printf("\n[1] Sons (24 000 amostras por segundo, volume da v1)\n");
    const struct {
        Som s;
        double seg;
    } esperado[] = {{Som::Jingle, 1.23}, {Som::Susto, .18}, {Som::Carinho, .94}, {Som::Danca, 32 * 60.0 / 140}};
    for (auto& e : esperado) {
        sons::Sintetizador sint(24000, 9);
        sint.tocar(e.s);
        std::vector<int16_t> a;
        int16_t buf[240];
        int feitas = 0, depois = 0, pico = 0;
        for (int k = 0; k < 24000 * 20 / 240 && (sint.tocando() || depois < 240 * 4); k++) {
            const bool antes = sint.tocando();
            const int n = sint.gerar(buf, 240);
            feitas += n;
            for (int i = 0; i < 240; i++) {
                if (i < n) {
                    a.push_back(buf[i]);
                    pico = std::max(pico, std::abs(int(buf[i])));
                } else if (buf[i] != 0) {
                    pico = 99999;  // depois do fim tem que ser zero
                }
            }
            if (!antes) depois += 240;
        }
        const double seg = feitas / 24000.0;
        confere(std::fabs(seg - e.seg) < .01 && std::fabs(seg - sint.duracao(e.s)) < .001,
                (std::string(sons::nome(e.s)) + ": duracao certa").c_str(), fmt("%.3f s (esperado %.3f)", seg, e.seg));
        confere(pico > 1000 && pico <= int(32000 * sint.volume) + 1,
                (std::string(sons::nome(e.s)) + ": volume dentro do limite, silencio no fim").c_str(), fmt("pico %.0f", pico));
        const std::string arq = saida + "\\som_" + sons::nome(e.s) + ".wav";
        confere(grava_wav(arq, a, 24000), (std::string("gravou ") + "saida\\som_" + sons::nome(e.s) + ".wav").c_str());
    }
}

// ---------- 2. ouvidos ----------
void teste_ouvidos() {
    std::printf("\n[2] Ouvidos\n");
    {
        Ouvidos ouv(avisar);
        Sinal s;
        s.quieto(20);
        const Ouvidoria r = escuta(ouv, s);
        confere(r.itens.empty(), "sala quieta por 20 s: nada", fmt("%.0f avisos", double(r.itens.size())));
    }
    {
        Ouvidos ouv(avisar);
        Sinal s;
        s.quieto(10);
        const double palma1 = s.t();
        s.palma();
        s.quieto(5);
        s.palma();  // 5 s depois: ainda descansando do susto (30 s)
        s.quieto(3);
        const Ouvidoria r = escuta(ouv, s);
        const auto* p = r.primeiro(Ouviu::Susto);
        confere(p && p->t - palma1 < .25 && r.conta(Ouviu::Susto) == 1, "palma: um susto, em menos de 0,25 s",
                p ? fmt("%.2f s depois, %.0f sustos", p->t - palma1, r.conta(Ouviu::Susto)) : "nenhum susto");
        confere(r.conta(Ouviu::Musica) == 0, "palma nao e musica");
    }
    {
        Ouvidos ouv(avisar);
        Sinal s;
        s.quieto(10);
        s.voz(15);
        s.quieto(2);
        const Ouvidoria r = escuta(ouv, s);
        confere(r.conta(Ouviu::Susto) == 0, "voz (15 s): sem susto", fmt("%.0f sustos", r.conta(Ouviu::Susto)));
        confere(r.conta(Ouviu::Musica) == 0, "voz: nao e musica", fmt("%.0f avisos de musica", r.conta(Ouviu::Musica)));
    }
    {
        Ouvidos ouv(avisar);
        Sinal s;
        s.quieto(8);
        const double ini = s.t();
        s.danca();
        const double fim = s.t();
        s.quieto(8);
        const Ouvidoria r = escuta(ouv, s);
        const auto* m = r.primeiro(Ouviu::Musica);
        confere(m && m->t - ini < 6, "musica da danca: ouviu musica em menos de 6 s",
                m ? fmt("%.1f s depois de comecar", m->t - ini) : "nao ouviu");
        // andamento e batida no último aviso de música
        const Ouvidoria::Item* u = nullptr;
        for (auto& i : r.itens)
            if (i.o == Ouviu::Musica) u = &i;
        if (u) {
            const double periodo = double(Ouvidos::TAXA * 60 / 140) / Ouvidos::TAXA;  // batida da música (amostras inteiras)
            double erro = std::fmod(u->batida - ini, periodo);
            if (erro > periodo / 2) erro -= periodo;
            confere(std::fabs(u->bpm - 140) < 4, "andamento: 140 batidas por minuto", fmt("%.1f", u->bpm));
            confere(std::fabs(erro) < .06, "batida no lugar certo (menos de 60 ms)", fmt("%.0f ms", erro * 1000));
        } else {
            confere(false, "andamento e batida", "sem aviso de musica");
        }
        const auto* p = r.primeiro(Ouviu::MusicaParou);
        confere(p && p->t > fim && p->t - fim < 6, "a musica parou: avisa em menos de 6 s",
                p ? fmt("%.1f s depois do fim", p->t - fim) : "nao avisou");
        confere(r.conta(Ouviu::Susto) == 0, "musica nao assusta");
    }
    {
        Ouvidos ouv(avisar);
        Sinal s;
        s.quieto(8);
        const double ini = s.t();
        s.batida120(12);
        const Ouvidoria r = escuta(ouv, s);
        const auto* m = r.primeiro(Ouviu::Musica);
        const Ouvidoria::Item* u = nullptr;
        for (auto& i : r.itens)
            if (i.o == Ouviu::Musica) u = &i;
        confere(m != nullptr, "batida a 120 por minuto: ouviu musica", m ? fmt("%.1f s depois", m->t - ini) : "nao ouviu");
        if (u) {
            double erro = std::fmod(u->batida - ini, .5);
            if (erro > .25) erro -= .5;
            confere(std::fabs(u->bpm - 120) < 4, "andamento: 120", fmt("%.1f", u->bpm));
            confere(std::fabs(erro) < .06, "batida no lugar certo", fmt("%.0f ms", erro * 1000));
        }
    }
    {
        Ouvidos ouv(avisar);
        Sinal s;
        s.quieto(8);
        const double ini = s.t();
        s.danca();
        const double fim = s.t();
        s.palma();
        s.quieto(8);
        const Ouvidoria r = escuta(ouv, s, 0, ini, fim);  // a música é o próprio som
        confere(r.itens.empty(), "o proprio som (musica e palma logo depois): nada",
                fmt("%.0f avisos", double(r.itens.size())));
    }
}

// ---------- 3. comportamento ----------
std::vector<Som> tocados;
void anota(Som s) { tocados.push_back(s); }

void teste_comportamento() {
    std::printf("\n[3] Comportamento com som\n");
    nebulosa::Animador anim(B, 4);
    comportamento::Comportamento c(anim, B, avisar_bicho, 3);
    c.ao_tocar(anota);
    double agora = 0;
    auto anda = [&](double seg) {
        const int n = int(std::lround(seg * 30));
        for (int i = 0; i < n; i++) {
            agora += 1.0 / 30;
            c.passo(agora);
            anim.passo(1.f / 30);
        }
    };
    anda(2);
    c.evento(comportamento::Evento::Barulho, agora);
    confere(!tocados.empty() && tocados.back() == Som::Susto, "barulho: toca o \"Iiih!\"");
    anda(4);
    tocados.clear();
    c.evento(comportamento::Evento::Carinho, agora);
    confere(!tocados.empty() && tocados.back() == Som::Carinho, "carinho: toca o \"uuuh~\"");
    anda(5);

    // música ouvida: avisos a cada 0,5 s por 6 s
    const float humor0 = c.humor();
    for (int k = 0; k < 12; k++) {
        c.musica(128, agora - .1, agora);
        anda(.5);
    }
    const std::string rosto = B.poses[anim.pose()].id;
    confere(c.dancando(agora) && anim.dancando(), "musica: dancando", rosto);
    confere(rosto == "feliz", "rosto feliz enquanto danca (a pose dancando chega na etapa 6)", rosto);
    confere(c.humor() > humor0, "musica alegra", fmt("humor %.1f -> %.1f", humor0, c.humor()));
    anda(4);
    confere(!c.dancando(agora) && !anim.dancando(), "3 s sem musica: para de dancar");

    tocados.clear();
    c.dancar(agora);
    confere(!tocados.empty() && tocados.back() == Som::Danca && c.dancando(agora), "dancar: toca a musica e danca");
    anda(13);
    confere(c.dancando(agora), "continua dancando ate o fim da musica");
    anda(1);
    confere(!c.dancando(agora), "parou com a musica");
}

}  // namespace

int main(int argc, char** argv) {
    const std::string aqui = argc > 1 ? argv[1] : ".";
    teste_sons(aqui + "\\saida");
    teste_ouvidos();
    teste_comportamento();
    std::printf("\nteste_ouvidos: %s (%d falhas)\n", falhas ? "FALHOU" : "PASSOU", falhas);
    return falhas ? 1 : 0;
}
