#include "brincadeira.h"

#include <cmath>

namespace encontros {

namespace {
constexpr uint8_t MARCA[4] = {'A', 'B', '+', 1};
constexpr double ENVIO = .15, SUMIU = 1.5, ESPERA = 5;
constexpr float PI = 3.14159265f;
float suave(double t) {
    const float k = t < 0 ? 0.f : t > 1 ? 1.f : float(t);
    return k * k * (3 - 2 * k);
}
}  // namespace

const char* nome(Jogo j) {
    static const char* const N[] = {"pega-pega", "espelho", "danca", "troca de lugar"};
    return j < Jogo::N ? N[int(j)] : "?";
}

void escrever(const Recado& r, uint8_t b[TAM_RECADO]) {
    for (int i = 0; i < 4; i++) b[i] = MARCA[i], b[8 + i] = uint8_t(r.para >> (8 * i));
    b[4] = r.tipo;
    b[5] = uint8_t(r.jogo);
    b[6] = uint8_t(r.ms), b[7] = uint8_t(r.ms >> 8);
}

bool ler(const uint8_t* b, size_t n, Recado& r) {
    if (n != TAM_RECADO) return false;
    for (int i = 0; i < 4; i++)
        if (b[i] != MARCA[i]) return false;
    if (b[4] > Recado::Pedido || b[5] >= uint8_t(Jogo::N)) return false;
    r.tipo = Recado::Tipo(b[4]);
    r.jogo = Jogo(b[5]);
    r.ms = uint16_t(b[6] | b[7] << 8);
    r.para = uint32_t(b[8]) | uint32_t(b[9]) << 8 | uint32_t(b[10]) << 16 | uint32_t(b[11]) << 24;
    return true;
}

void Brincadeira::mediu(int sinal, double agora) {
    amigo_.sinal = amigo_.vezes ? amigo_.sinal + .3f * (float(sinal) - amigo_.sinal) : float(sinal);
    if (amigo_.vezes < 100) amigo_.vezes++;
    amigo_.em = agora;
}

void Brincadeira::ouviu(uint32_t origem, const Cartao& c, int sinal, double agora) {
    if (origem == eu_) return;
    if (origem != amigo_.origem) {  // outro toy: só troca se este sumiu ou está bem mais longe
        const bool livre = fase_ == Fase::Livre || fase_ == Fase::Cansado;
        if (!livre || (amigo_.vezes && agora - amigo_.em < 6 && float(sinal) < amigo_.sinal + 6)) return;
        amigo_ = {};
        amigo_.origem = origem;
        if (fase_ == Fase::Cansado) ir(Fase::Livre, agora);
    }
    amigo_.cartao = c;
    mediu(sinal, agora);
}

void Brincadeira::recado(const Recado& r, uint32_t origem, int sinal, double agora) {
    if (r.para != eu_ || origem != amigo_.origem || !amigo_.vezes) return;
    mediu(sinal, agora);
    if (r.tipo == Recado::Pedido) {
        if (conduz() && !na_tela()) forcado_ = int(r.jogo), pausa_ate_ = 0, ir(Fase::Livre, agora);
        return;
    }
    if (r.tipo == Recado::Tchau) {
        if (fase_ == Fase::Brincando) ate_o_fim_ = false, ir(Fase::Saindo, agora);
        return;
    }
    amigo_.recado_em = agora;
    if (conduz()) {
        if (fase_ == Fase::Chamando) inicio_ = agora, ate_o_fim_ = false, ir(Fase::Brincando, agora);
        return;
    }
    if (fase_ == Fase::Livre || (fase_ == Fase::Cansado && agora - mudou_ > 3)) {
        // Só começa do começo, e quem confere se pode é o passo().
        if (r.ms < 1000) jogo_ = r.jogo, pedidos_ = 0, ir(Fase::Chamando, agora);
    }
    if (fase_ == Fase::Chamando || fase_ == Fase::Brincando) inicio_ = agora - r.ms / 1000.;
}

void Brincadeira::pedir(Jogo j, double agora) {
    if (na_tela() || !amigo_.vezes) return;
    if (conduz()) forcado_ = int(j), pausa_ate_ = 0, ir(Fase::Livre, agora);
    else jogo_ = j, pedidos_ = 5;
}

void Brincadeira::passo(bool pode, double agora) {
    switch (fase_) {
        case Fase::Livre:
            if (!pode || !conduz() || !encostado(agora) || agora < pausa_ate_) break;
            sorteio_ ^= sorteio_ << 13, sorteio_ ^= sorteio_ >> 17, sorteio_ ^= sorteio_ << 5;
            jogo_ = forcado_ >= 0 ? Jogo(forcado_) : Jogo((int(jogo_) + 1 + int(sorteio_ % 3)) % int(Jogo::N));  // nunca repete
            forcado_ = -1;
            ir(Fase::Chamando, agora);
            break;
        case Fase::Chamando:
            if (!conduz()) {  // ouviu o chamado: aceita ou não
                if (pode && encostado(agora)) ate_o_fim_ = false, ir(Fase::Brincando, agora);
                else ir(Fase::Livre, agora);
            } else if (!pode || !encostado(agora) || agora - mudou_ > ESPERA) {
                pausa_ate_ = agora + ESPERA;
                ir(Fase::Livre, agora);
            }
            break;
        case Fase::Brincando:
            if (tempo(agora) >= DURA) ate_o_fim_ = true, ir(Fase::Saindo, agora);
            else if (!pode || amigo_.sinal < LONGE || agora - amigo_.recado_em > SUMIU) ate_o_fim_ = false, ir(Fase::Saindo, agora);
            break;
        case Fase::Saindo:
            if (agora - mudou_ >= SAI) ir(Fase::Cansado, agora);
            break;
        case Fase::Cansado:
            if (amigo_.sinal < LONGE || agora - amigo_.em > 8 || agora - mudou_ > DESCANSO) ir(Fase::Livre, agora);
            break;
    }
}

bool Brincadeira::mandar(Recado& r, double agora) {
    const bool tchau = fase_ == Fase::Saindo && !ate_o_fim_, pedido = pedidos_ > 0 && !na_tela();
    if (agora < prox_envio_ || !((fase_ == Fase::Chamando && conduz()) || fase_ == Fase::Brincando || tchau || pedido)) return false;
    prox_envio_ = agora + ENVIO;
    r.tipo = tchau ? Recado::Tchau : pedido ? Recado::Pedido : Recado::Brincar;
    if (r.tipo == Recado::Pedido) pedidos_--;
    r.jogo = jogo_;
    const double t = tempo(agora) * 1000;
    r.ms = fase_ != Fase::Brincando || t < 1 ? uint16_t(fase_ == Fase::Brincando) : uint16_t(t);
    r.para = amigo_.origem;
    return true;
}

// ---- A coreografia ----

Instante instante(Jogo j, double t, bool conduz, double saindo) {
    const float lado = conduz ? 1.f : -1.f;  // onde o amigo aparece
    const float C = 206;
    Instante q = {{"feliz", lado * .8f, .1f, false}, {"feliz", -lado * .8f, .1f, false}, false, C + lado * 150, 236, 190};
    const double meio = t - 1;  // a brincadeira começa depois que o amigo entrou
    if (j == Jogo::PegaPega && meio >= 0 && saindo < 0) {
        // Corre em volta da tela; a cada 4 s um pega o outro e os papéis trocam.
        const int vez = int(meio / 4);
        const float k = float(meio / 4 - vez), para = vez % 2 ? -1.f : 1.f;
        const bool fujo = (vez % 2 == 0) == conduz;
        const float volta = .5f * (1 - std::cos(PI * std::fmin(1.f, k / .8f)));  // 0 a 1, e para
        const float a = (conduz ? 0.f : PI) + lado * para * 2 * PI * volta + .2f;
        const float pega = k > .8f ? std::sin(PI * (k - .8f) / .2f) : 0;  // o encontrão
        q.x = C + std::cos(a) * (150 - 45 * pega), q.y = C + std::sin(a) * (150 - 45 * pega);
        q.d = 180 + 30 * pega;
        q.eu = {pega > 0 ? "feliz" : fujo ? "assustado" : "curioso", .9f * std::cos(a), .9f * std::sin(a), false};
        q.amigo = {pega > 0 ? "feliz" : fujo ? "curioso" : "assustado", -.9f * std::cos(a), -.9f * std::sin(a), false};
    } else if (j == Jogo::Espelho && meio >= 0) {
        // Quem conduz faz uma cara, e o outro imita meio segundo depois.
        static const char* const CARAS[] = {"curioso", "assustado", "sono", "bravo", "carinho", "tonto", "feliz"};
        const auto cara = [](double s) { return CARAS[s < 0 ? 0 : int(s / 2) % 7]; };
        const char *dele = cara(meio), *imita = meio < .5 ? "feliz" : cara(meio - .5);
        q.eu.pose = conduz ? dele : imita;
        q.amigo.pose = conduz ? imita : dele;
    } else if (j == Jogo::Danca && meio >= 0) {
        q.eu = {"dancando", 0, 0, true}, q.amigo = {"dancando", 0, 0, true};
        q.y += 10 * std::fabs(std::sin(float(meio) * PI * 140 / 60));
    } else if (j == Jogo::Troca && t >= 3 && t < 13) {
        // A bolha cresce e toma a tela; o outro volta pela borda. Aos 11 s, o contrário.
        const double ida = t - 3, volta = t - 11;
        const double s = volta >= 0 ? volta : ida;
        q.amigo_no_fundo = volta >= 0 ? s < .8 : s >= .8;
        if (s < .8) {
            const float k = suave(s / .8);
            q.x += (C - q.x) * k, q.y += (C - q.y) * k, q.d += (412 - q.d) * k;
        } else {
            q.x += lado * 190 * (1 - suave((s - .8) / .6));
        }
        if (q.amigo_no_fundo) q.eu.ox = -q.eu.ox, q.amigo.ox = -q.amigo.ox;
        const char* cara = s < .8 ? "assustado" : "curioso";
        q.eu.pose = q.amigo.pose = s < 2 ? cara : "feliz";
    }
    if (t < .7) q.x += lado * 190 * (1 - suave(t / .7));
    if (saindo >= 0) {  // sai pela borda, dando tchau
        q.amigo_no_fundo = false;
        q.eu = {"feliz", lado * .8f, .1f, false}, q.amigo = {"feliz", -lado * .8f, .1f, false};
        q.x = C + lado * (150 + 190 * suave(saindo / Brincadeira::SAI)), q.y = 236, q.d = 190;
    }
    return q;
}

}  // namespace encontros
