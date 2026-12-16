#include "telas.h"

#include "cristal.h"
#include "encontros.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <new>

namespace telas {

using contratos::Registro;
using contratos::Tipo;
using desenho::Cor;

namespace {

constexpr float C = 206.f, PI = 3.14159265f;
// O mapa: diâmetro do rosto no centro e dos vizinhos, e a distância entre eles.
constexpr float D_MINI = 136.f, D_VIZINHO = 88.f, PASSO_MAPA = 130.f;
constexpr float D_GRANDE = 184.f, Y_GRANDE = 130.f, Y_USAR = 366.f;
constexpr float Y_AJUSTE = 116.f, PASSO_AJUSTE = 52.f;

constexpr Cor PRETO{0, 0, 0}, BRANCO{255, 255, 255}, CINZA{150, 156, 175}, ESTRELA{120, 130, 170};
constexpr Cor DESTAQUE{255, 214, 102}, VAZIO{28, 31, 44};

// Uma casa do mapa na tela, vista pela câmera.
void na_tela(Celula c, Navegador::Camera cam, float& x, float& y) {
    const float q = float(c.q) - cam.q, r = float(c.r) - cam.r;
    x = C + PASSO_MAPA * (q + r / 2);
    y = C + PASSO_MAPA * r * .8660254f;
}

// O diâmetro de um rosto a `d` casas do centro da câmera: grande no meio, some depois dos vizinhos.
float diametro(float d) {
    return d <= 1 ? D_MINI + (D_VIZINHO - D_MINI) * d : D_VIZINHO * (1 - (d - 1) / .6f);
}

const char* nome_nivel(int n) {
    static const char* const N[] = {"Comum", "Incomum", "Raro", "Épico", "Lendário"};
    return n >= 0 && n < 5 ? N[n] : "";
}

const char* nome_tipo(Tipo t) {
    switch (t) {
        case Tipo::Nativo: return "Nativo";
        case Tipo::Ovo: return "De cristal";
        case Tipo::Filho: return "Filho";
        case Tipo::Amigo: return "Amigo";
    }
    return "";
}

// O id do pacote não tem acento.
const char* nome_arquetipo(const char* id) { return std::strcmp(id, "eletrico") == 0 ? "Elétrico" : id; }

// Fases de docs/ux/toy.md: filhote até o dia 7, jovem até o 30, depois adulto.
const char* nome_fase(int dias_vida) { return dias_vida < 7 ? "Filhote" : dias_vida < 30 ? "Jovem" : "Adulto"; }

// A raridade em cinco pontos.
void pontos_nivel(Papel& p, int nivel, float y, Cor cor) {
    for (int i = 0; i < 5; i++) {
        const float x = C + 22.f * float(i - 2);
        if (i <= nivel) p.disco(x, y, 6, cor);
        else p.anel(x, y, 5, 2, cor, .5f);
    }
}

// Texto centralizado que cabe em `max` de largura: encolhe a letra se precisar.
void texto_que_cabe(Papel& p, const char* t, float y, float altura, float max, Cor cor, float alfa = 1.f) {
    const float w = Papel::largura_do_texto(t, altura);
    p.texto(t, C, y, w > max ? altura * max / w : altura, cor, alfa);
}

}  // namespace

int vaga_na_posicao(const colecao::Colecao& c, int posicao) {
    if (posicao < 0) return -1;
    for (int i = 0; i < c.capacidade(); i++)
        if (c.em(i) && posicao-- == 0) return i;
    return -1;
}

int posicao_da_vaga(const colecao::Colecao& c, int vaga) {
    if (!c.em(vaga)) return -1;
    int n = 0;
    for (int i = 0; i < vaga; i++) n += c.em(i) != nullptr;
    return n;
}

int lugar_em(float px, float py) {
    for (int i = 0; i < 7; i++) {
        float x, y;
        na_tela(i ? vizinha({}, i - 1) : Celula{}, {}, x, y);
        if (std::hypot(px - x, py - y) <= (i ? D_VIZINHO : D_MINI) / 2 + 6) return i;
    }
    return -1;
}

bool no_usar_rosto(float x, float y) { return std::fabs(x - C) < 120 && std::fabs(y - Y_USAR) < 28; }

Ajuste ajuste_em(float x, float y) {
    const int k = int(std::floor((y - Y_AJUSTE) / PASSO_AJUSTE + .5f));
    return std::fabs(x - C) < 165 && k >= 0 && k < int(Ajuste::N) ? Ajuste(k) : Ajuste::N;
}

// ---- Pintor ----

Pintor::Pintor(const nebulosa::Pacote& pacote, int largura_tela, void* (*reservar)(size_t))
    : pacote_(pacote), w_(largura_tela) {
    const int lado = int(D_MINI * float(w_) / 412), lado_g = int(D_GRANDE * float(w_) / 412);
    void* p = reservar(sizeof(Papel));
    void* c = reservar(sizeof(nebulosa::Cena));
    nascido_ = static_cast<nebulosa::Nascido*>(reservar(sizeof(nebulosa::Nascido)));
    anim_ = reservar(sizeof(nebulosa::Animador));
    quadro_ = reservar(desenho::Quadro::bytes_necessarios(lado_g, lado_g));
    if (p) papel_ = new (p) Papel();
    if (c) cena_ = new (c) nebulosa::Cena();
    pronto_ = papel_ && cena_ && nascido_ && anim_ && quadro_;
    for (int i = 0; i <= GUARDADAS; i++) {
        Miniatura& m = i < GUARDADAS ? mini_[i] : grande_;
        m.lado = i < GUARDADAS ? lado : lado_g;
        m.px = static_cast<uint16_t*>(reservar(size_t(m.lado) * size_t(m.lado) * 2));
        pronto_ = pronto_ && m.px;
    }
}

void Pintor::dar_dono(Miniatura& m, const Registro& r) {
    const bool cinza = !(r.flags & contratos::MEU);
    if (m.uso && m.dna == r.dna && m.arquetipo == r.arquetipo && m.linha == r.linha && m.cinza == cinza) return;
    m.feita = false;
    m.dna = r.dna, m.arquetipo = r.arquetipo, m.linha = r.linha, m.cinza = cinza;
    m.nivel = -1;
}

int Pintor::pedir(const Registro& r) {
    const bool cinza = !(r.flags & contratos::MEU);
    int k = 0;
    for (int i = 0; i < GUARDADAS; i++) {
        const Miniatura& m = mini_[i];
        if (m.uso && m.dna == r.dna && m.arquetipo == r.arquetipo && m.linha == r.linha && m.cinza == cinza) {
            k = i;
            break;
        }
        if (m.uso < mini_[k].uso) k = i;
    }
    dar_dono(mini_[k], r);
    mini_[k].uso = ++relogio_;
    return k;
}

const nebulosa::Cena* Pintor::rosto_de(const Registro& r) {
    char codigo[16];
    contratos::codigo_do_dna(r.dna, codigo);
    if (r.arquetipo >= pacote_.n_arquetipos || r.linha >= nebulosa::N_EDICOES ||
        nebulosa::nascer(pacote_, codigo, r.arquetipo, r.linha, *nascido_))
        return nullptr;
    auto* a = new (anim_) nebulosa::Animador(nascido_->b, 1);
    a->passo(1.f / 60);
    a->montar(*cena_);
    a->~Animador();
    return cena_;
}

void Pintor::fazer(Miniatura& m) {
    const int n = m.lado * m.lado;
    m.feita = true;  // se não der para nascer, fica o círculo vazio
    for (int k = 0; k < n; k++) m.px[k] = 0;
    Registro r;
    r.dna = m.dna, r.arquetipo = m.arquetipo, r.linha = m.linha;
    if (!rosto_de(r)) return;
    m.nivel = nascido_->nivel;
    desenho::Quadro q(m.lado, m.lado, quadro_);
    q.definir_escala(float(m.lado) / 412);
    q.limpar(cena_->fundo);
    desenho::desenhar_lista(q, cena_->lista());
    q.cantos_redondos();
    q.para_rgb565(m.px);
    if (!m.cinza) return;
    for (int k = 0; k < n; k++) {
        const uint16_t v = uint16_t(m.px[k] << 8 | m.px[k] >> 8);
        const int luz = ((v >> 11) * 8 * 77 + (v >> 5 & 63) * 4 * 150 + (v & 31) * 8 * 29) >> 8;
        const uint16_t g = uint16_t(luz >> 3 << 11 | luz >> 2 << 5 | luz >> 3);
        m.px[k] = uint16_t(g << 8 | g >> 8);
    }
}

void Pintor::antecipar(const colecao::Colecao* c, int foco, int raio) {
    if (!c) return;
    const Celula meio = celula(foco);
    for (int q = -raio; q <= raio; q++)
        for (int r = -raio; r <= raio; r++) {
            const Celula v{meio.q + q, meio.r + r};
            if (distancia(v, meio) > raio) continue;
            const Registro* reg = c->em(vaga_na_posicao(*c, indice_da(v)));
            if (reg) pedir(*reg);
        }
}

void Pintor::preparar(const Registro& r) {
    Miniatura& m = mini_[pedir(r)];
    if (!m.feita) fazer(m);
}

Pintor::Feito Pintor::preparar_um() {
    if (ver_grande_ && !grande_.feita) return fazer(grande_), Feito::AVista;
    for (int i = 0; i < n_postos_; i++)
        if (!mini_[postos_[i].mini].feita) return fazer(mini_[postos_[i].mini]), Feito::AVista;
    for (auto& m : mini_)
        if (m.uso && !m.feita) return fazer(m), Feito::Escondido;
    return Feito::Nada;
}

void Pintor::colar(uint16_t* quadro, int de, int ate) const {
    const float e = float(w_) / 412;
    // O rostinho com diâmetro d, encolhido com interpolação entre os 4 pixels vizinhos.
    const auto por = [&](const Miniatura& m, float x, float y, float diam) {
        const int d = int(diam * e + .5f);
        if (!m.feita || d < 4) return;
        const int x0 = int(std::lround(x * e)) - d / 2, y0 = int(std::lround(y * e)) - d / 2;
        const auto abrir = [](uint16_t v) {  // RGB565 com espaço entre as cores, para somar tudo junto
            const uint32_t c = uint16_t(v << 8 | v >> 8);
            return (c | c << 16) & 0x07E0F81Fu;
        };
        const int passo = (m.lado << 8) / d, meio = passo / 2 - 128;
        const auto origem = [&](int i, int& k, int& f) {  // pixel e fração (0 a 31) de onde vem
            int s = i * passo + meio;
            s = s < 0 ? 0 : s > (m.lado - 1) << 8 ? (m.lado - 1) << 8 : s;
            k = s >> 8, f = (s & 255) >> 3;
        };
        for (int j = de > y0 ? de - y0 : 0; j < d && y0 + j < ate; j++) {
            int sy, fy;
            origem(j, sy, fy);
            const uint16_t* l0 = m.px + sy * m.lado;
            const uint16_t* l1 = sy + 1 < m.lado ? l0 + m.lado : l0;
            uint16_t* para = quadro + (y0 + j) * w_ + x0;
            for (int i = 0; i < d; i++) {
                if (x0 + i < 0 || x0 + i >= w_) continue;
                int sx, fx;
                origem(i, sx, fx);
                const int s1 = sx + 1 < m.lado ? sx + 1 : sx;
                if (!(l0[sx] | l0[s1] | l1[sx] | l1[s1])) continue;  // preto = fora do rostinho
                const uint32_t p11 = uint32_t(fx * fy) >> 5, p01 = uint32_t(fx) - p11, p10 = uint32_t(fy) - p11;
                const uint32_t soma = abrir(l0[sx]) * (32 - p01 - p10 - p11) + abrir(l0[s1]) * p01 +
                                      abrir(l1[sx]) * p10 + abrir(l1[s1]) * p11;
                const uint32_t s = (soma >> 5) & 0x07E0F81Fu;
                const uint16_t v = uint16_t(s | s >> 16);
                para[i] = uint16_t(v << 8 | v >> 8);
            }
        }
    };
    if (ver_grande_) por(grande_, C, Y_GRANDE, D_GRANDE);
    for (int i = 0; i < n_postos_; i++) por(mini_[postos_[i].mini], postos_[i].x, postos_[i].y, postos_[i].d);
}

const Papel& Pintor::card(const colecao::Colecao* c, int vaga, const char* data) {
    Papel& p = *papel_;
    p.limpar(PRETO);
    n_postos_ = 0;
    const Registro* r = c ? c->em(vaga) : nullptr;
    ver_grande_ = r != nullptr;
    if (!r) return p;
    char t[40];
    dar_dono(grande_, *r);
    grande_.uso = 1;
    const bool meu = r->flags & contratos::MEU, ativo = r->flags & contratos::ATIVO;
    p.disco(C, Y_GRANDE, D_GRANDE / 2, VAZIO);
    p.anel(C, Y_GRANDE, D_GRANDE / 2 + 5, 4, ativo ? DESTAQUE : meu ? ESTRELA : CINZA);
    contratos::codigo_do_dna(r->dna, t);
    texto_que_cabe(p, t, 252, 24, 290, BRANCO);
    if (r->arquetipo < pacote_.n_arquetipos)
        texto_que_cabe(p, nome_arquetipo(pacote_.arquetipos[r->arquetipo].id), 283, 16, 250, CINZA);
    const char* nivel = grande_.feita ? nome_nivel(grande_.nivel) : "";
    std::snprintf(t, sizeof(t), "%s%s%s", meu ? nome_tipo(r->tipo) : r->tipo == Tipo::Amigo ? "Amigo" : encontros::laco(r->contador), *nivel ? " - " : "", nivel);
    texto_que_cabe(p, t, 308, 16, 240, CINZA);
    if (*data) {
        std::snprintf(t, sizeof(t), "%s %s", meu ? "Nasceu" : "Desde", data);
        if (!meu && r->contador) {
            const size_t n = std::strlen(t);
            std::snprintf(t + n, sizeof(t) - n, " - %d vezes", int(r->contador) + 1);
        }
        texto_que_cabe(p, t, 333, 14, 250, CINZA, .8f);
    }
    if (ativo) p.texto("Ativo", C, Y_USAR, 18, DESTAQUE);
    else if (meu) p.texto("Usar rosto", C, Y_USAR, 18, BRANCO);
    return p;
}

const Papel& Pintor::constelacao(const colecao::Colecao* c, int foco, Navegador::Camera cam) {
    Papel& p = *papel_;
    p.limpar(PRETO);
    n_postos_ = 0;
    ver_grande_ = false;
    const Celula meio = celula(foco);
    for (int q = -2; q <= 2; q++)
        for (int r = -2; r <= 2; r++) {
            const Celula v{meio.q + q, meio.r + r};
            float x, y;
            na_tela(v, cam, x, y);
            const float longe = std::hypot(x - C, y - C) / PASSO_MAPA, d = diametro(longe);
            if (distancia(v, meio) > 2 || d < 6) continue;
            const Registro* reg = c ? c->em(vaga_na_posicao(*c, indice_da(v))) : nullptr;
            if (!reg) {
                p.disco(x, y, 4.f * d / D_VIZINHO, ESTRELA, .7f);  // lugar vazio: uma estrelinha
                continue;
            }
            const int mini = pedir(*reg);
            if (!mini_[mini].feita) p.disco(x, y, d / 2 - 1, VAZIO);  // enquanto o rostinho não fica pronto
            const float foco_aqui = longe < .5f ? 1 - 2 * longe : 0;  // 1 = bem no centro
            if (foco_aqui > 0) p.anel(x, y, d / 2 + 4, 4, BRANCO, foco_aqui);
            if (reg->flags & contratos::ATIVO) p.anel(x, y, d / 2 + 4 + 7 * foco_aqui, 4, DESTAQUE);
            postos_[n_postos_++] = {mini, x, y, d};
        }
    return p;
}

// ---- Astrolábio ----

namespace {
// Uma cor por elemento: fogo, terra, ar e água, na ordem dos signos.
constexpr Cor ELEMENTO[4] = {{255, 122, 92}, {140, 214, 120}, {255, 214, 102}, {104, 182, 255}};
constexpr float R_RODA = 150.f, MAPA = 190.f, X_MAPA = C - MAPA / 2, Y_MAPA = 100.f, D_ANDA = 46.f;

void na_roda(float casa, float& x, float& y) {  // 0 = o topo
    const float a = (casa * 30 - 90) * PI / 180;
    x = C + R_RODA * std::cos(a), y = C + R_RODA * std::sin(a);
}

Cor entre(Cor a, Cor b, float k) {
    const auto f = [k](uint8_t x, uint8_t y) { return uint8_t(float(x) + (float(y) - float(x)) * k); };
    return {f(a.r, b.r), f(a.g, b.g), f(a.b, b.b)};
}

// 12345 vira 12.345
void milhar(char* t, size_t n, uint32_t v) {
    if (v < 1000) std::snprintf(t, n, "%u", unsigned(v));
    else if (v < 1000000) std::snprintf(t, n, "%u.%03u", unsigned(v / 1000), unsigned(v % 1000));
    else std::snprintf(t, n, "%u.%03u.%03u", unsigned(v / 1000000), unsigned(v / 1000 % 1000), unsigned(v % 1000));
}
}  // namespace

// Um cadeado pequeno, com um respiro preto em volta.
static void cadeado(Papel& p, float x, float y, float alfa) {
    p.disco(x, y, 18, PRETO, alfa);
    p.arco(x, y - 2, 6, 180, 360, 3.5f, BRANCO, alfa);
    p.risco(x - 4, y + 4, x + 4, y + 4, 11, BRANCO, alfa);
}

int casa_em(float px, float py) {
    if (std::hypot(px - C, py - C) < 95) return 0;
    for (int s = 0; s < jornada::SIGNOS; s++) {
        float x, y;
        na_roda(float(s), x, y);
        if (std::hypot(px - x, py - y) < (s ? 37 : 46)) return s;
    }
    return -1;
}

const Papel& Pintor::astrolabio(uint32_t passos, int s, float topo, const Registro* ativo) {
    Papel& p = *papel_;
    p.limpar(PRETO);
    n_postos_ = 0;
    ver_grande_ = false;
    const jornada::Lugar l = jornada::onde(passos);
    char t[48], a[16], b[16];
    if (s < 0 || s >= jornada::SIGNOS) {
        // A roleta: no topo, o escolhido, grande e na cor dele; os outros, pequenos e cinza.
        constexpr float N = float(jornada::SIGNOS);
        for (int i = 0; i < jornada::SIGNOS; i++) {
            float casa = std::fmod(float(i) - topo, N), x, y;
            if (casa > N / 2) casa -= N;
            if (casa < -N / 2) casa += N;
            na_roda(casa, x, y);
            const float k = std::fmax(0.f, 1 - std::fabs(casa));  // 1 = bem no topo
            const float r = 28 + 16 * k;
            const bool feito = i < l.signo, preso = i > l.signo;
            const Cor cor = preso ? CINZA : ELEMENTO[i % 4];
            if (k > .02f && feito) p.disco(x, y, r, cor, k);
            if (k > .02f && !feito) {
                p.anel(x, y, r - 2, 4, cor, .3f * k);
                const float f = i == l.signo ? float(l.estrela) / float(jornada::signo(i).n) : 0;
                if (f > 0) p.arco(x, y, r - 2, -90, -90 + 360 * f, 4, cor, k);
            }
            p.simbolo(jornada::signo(i).simbolo, x, y, 25 + 17 * k, entre(CINZA, feito ? PRETO : cor, k), preso ? .35f + .35f * k : .85f + .15f * k);
            if (preso && k > .02f) cadeado(p, x + 34, y + 30, k);
            if (i == l.signo) {  // o bichinho marca onde você está: do lado de fora ou, no topo, no canto
                const float fora = 33 * (1 - k) / R_RODA;
                const float bx = x + (x - C) * fora + 36 * k, by = y + (y - C) * fora + 30 * k;
                p.disco(bx, by, 19, PRETO);
                p.anel(bx, by, 16, 2, BRANCO);
                if (ativo) postos_[n_postos_++] = {pedir(*ativo), bx, by, 30};
                else p.disco(bx, by, 8, BRANCO);
            }
        }
        const int e = ((int(std::lround(topo)) % jornada::SIGNOS) + jornada::SIGNOS) % jornada::SIGNOS;
        const jornada::Signo& g = jornada::signo(e);
        texto_que_cabe(p, g.nome, C - 34, 26, 200, e > l.signo ? CINZA : ELEMENTO[e % 4]);
        texto_que_cabe(p, e == l.signo ? "Você está aqui" : e < l.signo ? "Completo" : "Bloqueado", C + 2, 16, 190, BRANCO);
        if (e == l.signo) std::snprintf(t, sizeof(t), "%d de %d estrelas", l.estrela, g.n);
        else if (l.acabou()) std::snprintf(t, sizeof(t), "Todos os signos");
        else std::snprintf(t, sizeof(t), "Você está em %s", jornada::signo(l.signo).nome);
        texto_que_cabe(p, t, C + 29, 14, 190, CINZA);
        milhar(a, sizeof(a), passos);
        std::snprintf(t, sizeof(t), "%s %s", a, passos == 1 ? "passo" : "passos");
        texto_que_cabe(p, t, C + 56, 12, 170, CINZA, .7f);
        return p;
    }

    const jornada::Signo& g = jornada::signo(s);
    const Cor cor = ELEMENTO[s % 4];
    const int feitas = jornada::alcancadas(l, s);
    const auto em = [&](int i, float& x, float& y) {
        if (i >= 0) {
            x = X_MAPA + MAPA * float(g.estrelas[i].x) / 100, y = Y_MAPA + MAPA * float(g.estrelas[i].y) / 100;
            return;
        }
        // a entrada da trilha: um pouco antes da primeira estrela
        float x0, y0, x1, y1;
        x0 = X_MAPA + MAPA * float(g.estrelas[0].x) / 100, y0 = Y_MAPA + MAPA * float(g.estrelas[0].y) / 100;
        x1 = X_MAPA + MAPA * float(g.estrelas[1].x) / 100, y1 = Y_MAPA + MAPA * float(g.estrelas[1].y) / 100;
        const float d = std::hypot(x1 - x0, y1 - y0);
        x = x0 + (x0 - x1) / d * 34, y = y0 + (y0 - y1) / d * 34;
    };
    float mx = 0, my = 0;
    for (int i = 0; i < g.n; i++) {
        float x0, y0, x1, y1;
        em(g.estrelas[i].de, x0, y0), em(i, x1, y1);
        if (i || s == l.signo) p.risco(x0, y0, x1, y1, 4, ESTRELA, i ? .45f : .25f);
        const float f = i < feitas ? 1.f : s == l.signo && i == l.estrela ? l.fracao() : 0.f;
        if (s == l.signo && i == l.estrela) mx = x0 + (x1 - x0) * f, my = y0 + (y1 - y0) * f;
        if (f > 0 && (i || s == l.signo)) p.risco(x0, y0, x0 + (x1 - x0) * f, y0 + (y1 - y0) * f, 6, cor);
    }
    for (int i = 0; i < g.n; i++) {
        float x, y;
        em(i, x, y);
        const bool final = i == g.n - 1;
        const float r = final ? 12.f : 8.f;
        p.disco(x, y, r + 3, PRETO);  // a trilha não encosta na estrela
        if (i < feitas) p.disco(x, y, r, cor);
        else p.anel(x, y, r - 1.5f, 3, final ? BRANCO : ESTRELA);
        if (final) {  // a última brilha
            for (int k = 0; k < 4; k++) {
                const float dx = k == 0 ? 1.f : k == 1 ? -1.f : 0.f, dy = k == 2 ? 1.f : k == 3 ? -1.f : 0.f;
                p.risco(x + dx * 17, y + dy * 17, x + dx * 22, y + dy * 22, 3, i < feitas ? cor : BRANCO);
            }
        }
    }
    if (s == l.signo) {
        p.disco(mx, my, D_ANDA / 2 + 4, PRETO);
        p.anel(mx, my, D_ANDA / 2 + 2, 3, BRANCO);
        if (ativo) postos_[n_postos_++] = {pedir(*ativo), mx, my, D_ANDA};
        else p.disco(mx, my, 10, BRANCO);
    }
    texto_que_cabe(p, g.nome, 50, 20, 200, cor);
    if (s != l.signo) {  // nos bloqueados não se entra
        p.texto("Completo", C, 346, 18, BRANCO);
    } else {
        std::snprintf(t, sizeof(t), "Fase %d.%d", s + 1, l.estrela + 1);
        p.texto(t, C, 338, 18, BRANCO);
        milhar(a, sizeof(a), l.andou), milhar(b, sizeof(b), l.meta);
        std::snprintf(t, sizeof(t), "%s de %s passos", a, b);
        texto_que_cabe(p, t, 364, 15, 205, CINZA);
    }
    return p;
}

// ---- Cristais (a tela Nebulosa) ----

namespace {
constexpr float Y_CRISTAL = 162.f, H_CRISTAL = 160.f, R_CRISTAL = 102.f, Y_FILEIRA = 338.f, ENTRE = 29.f;
float x_na_fileira(int i, int n) { return C + ENTRE * (float(i) - float(n - 1) / 2); }
}  // namespace

int cristal_em(float x, float y, int n) {
    if (n > 0 && std::hypot(x - C, y - Y_CRISTAL) < R_CRISTAL + 6) return NO_CENTRO;
    if (n < 2 || std::fabs(y - Y_FILEIRA) > 34) return -1;
    const int i = int(std::floor((x - x_na_fileira(0, n)) / ENTRE + .5f));
    return i >= 0 && i < n ? i : -1;
}

const Papel& Pintor::cristais(const jornada::Cristais& c, uint32_t passos, double t, float abrindo) {
    Papel& p = *papel_;
    p.limpar(PRETO);
    n_postos_ = 0;
    ver_grande_ = false;
    static const char* const NOME[] = {"Essência comum", "Essência rara", "Essência lendária"};
    char s[48], a[16], b[16];
    int q[jornada::NA_TELA];
    const int n = c.lista(passos, q), k = c.centro(passos);
    if (k < 0) {
        cristal(p, C, Y_CRISTAL, H_CRISTAL, CINZA, 0, false);
        p.anel(C, Y_CRISTAL, R_CRISTAL, 4, VAZIO);
        const int g = jornada::ganhos(passos);
        p.texto("Sem cristais", C, 290, 18, BRANCO);
        if (g < jornada::CRISTAIS) {
            int f = jornada::cristal(g).fase, i = 0;
            while (f >= jornada::signo(i).n) f -= jornada::signo(i++).n;
            std::snprintf(s, sizeof(s), "Próximo na fase %d.%d", i + 1, f + 1);
            texto_que_cabe(p, s, 318, 14, 240, CINZA);
        }
        return p;
    }
    const jornada::Cristal& este = jornada::cristal(k);
    const Cor cor = cor_da_essencia(este.tipo);
    const bool cheio = c.cheio(k);
    float x = C, y = Y_CRISTAL, h = H_CRISTAL;
    if (abrindo >= 0) {  // treme cada vez mais, cresce e racha
        const float f = std::fmin(1.f, abrindo / BRANCO_S);
        x += 9 * f * f * std::sin(abrindo * 47);
        y += 5 * f * f * std::sin(abrindo * 61);
        h *= 1 + .18f * f * f;
        for (int i = 0; i < 4; i++) p.disco(C, Y_CRISTAL, (40 + 18 * float(i)) * (.6f + f), cor, .14f * f);
        for (int i = 0; i < 10; i++) {  // a essência sendo puxada para dentro
            const float u = std::fmod(abrindo * 1.1f + float(i) * .1f, 1.f), ang = float(i) * 2.39996f;
            const float r = 175 - 115 * u;
            p.disco(C + r * std::cos(ang), Y_CRISTAL + .8f * r * std::sin(ang), 2 + 3 * u, BRANCO, u);
        }
    } else if (cheio) {
        const float onda = float(std::sin(t * 2.2));
        y += 4 * onda;
        for (int i = 0; i < 3; i++) p.disco(C, Y_CRISTAL, 94 - 18 * float(i), cor, .09f + .04f * onda);
    }
    cristal(p, x, y, h, cor, c.fracao(k), false);
    if (abrindo >= 0) {
        const float f = abrindo / BRANCO_S;
        static constexpr float RACHA[][4] = {{-.02f, -.3f, .07f, -.12f}, {.07f, -.12f, -.06f, .03f}, {-.06f, .03f, .04f, .25f},
                                             {.07f, -.12f, .22f, -.05f}, {-.06f, .03f, -.22f, .1f}};
        for (int i = 0; i < 5; i++)
            if (f > .35f + .1f * float(i)) p.risco(x + RACHA[i][0] * h, y + RACHA[i][1] * h, x + RACHA[i][2] * h, y + RACHA[i][3] * h, 4, BRANCO);
        return p;
    }
    p.anel(C, Y_CRISTAL, R_CRISTAL, 4, cor, .22f);
    if (cheio) p.anel(C, Y_CRISTAL, R_CRISTAL, 5, cor);
    else if (c.carga(k)) p.arco(C, Y_CRISTAL, R_CRISTAL, -90, -90 + 360 * c.fracao(k), 5, cor);
    texto_que_cabe(p, NOME[int(este.tipo)], 284, 16, 250, cor);
    if (cheio) {
        texto_que_cabe(p, "Toque para despertar", 306, 14, 250, BRANCO);
    } else {
        milhar(a, sizeof(a), uint32_t(c.carga(k))), milhar(b, sizeof(b), este.pede);
        std::snprintf(s, sizeof(s), "%s de %s passos", a, b);
        texto_que_cabe(p, s, 306, 14, 240, BRANCO);
    }
    if (n > 1)
        for (int i = 0; i < n; i++) {
            const float xi = x_na_fileira(i, n);
            const Cor ci = cor_da_essencia(jornada::cristal(q[i]).tipo);
            cristal(p, xi, Y_FILEIRA, q[i] == k ? 36.f : 27.f, ci, c.fracao(q[i]), true);
            if (c.cheio(q[i])) p.disco(xi, Y_FILEIRA + 24, 2.5f, BRANCO);  // pronto
        }
    if (const int e = c.esperando(passos)) {
        std::snprintf(s, sizeof(s), "Mais %d", e);
        p.texto(s, C, 378, 11, CINZA);
    }
    return p;
}

// Letra escura ou branca: a que der mais contraste com a cor do DNA.
static Cor tinta_sobre(Cor f) {
    return f.r * 299 + f.g * 587 + f.b * 114 > 140000 ? Cor{20, 20, 28} : BRANCO;
}

const Papel& Pintor::relogio(Cor fundo, const tm* d) {
    static const char* const SEMANA[] = {"Domingo", "Segunda", "Terça", "Quarta", "Quinta", "Sexta", "Sábado"};
    static const char* const MES[] = {"janeiro", "fevereiro", "março",    "abril",   "maio",     "junho",
                                      "julho",   "agosto",    "setembro", "outubro", "novembro", "dezembro"};
    Papel& p = *papel_;
    p.limpar(fundo);
    const Cor tinta = tinta_sobre(fundo);
    char t[40] = "--:--";
    if (d) std::snprintf(t, sizeof(t), "%02d:%02d", d->tm_hour, d->tm_min);
    texto_que_cabe(p, t, C, 96, 320, tinta);
    if (!d) return p;
    p.texto(SEMANA[d->tm_wday % 7], C, 108, 24, tinta);
    std::snprintf(t, sizeof(t), "%d de %s", d->tm_mday, MES[d->tm_mon % 12]);
    texto_que_cabe(p, t, 304, 24, 270, tinta);
    return p;
}

const Papel& Pintor::eu(const nebulosa::Nascido& n, const Registro* reg, Parte parte, const Sobre& sobre) {
    Papel& p = *papel_;
    const Cor f = n.b.fundo;
    p.limpar(f);
    const Cor tinta = tinta_sobre(f);

    // onde estamos: quatro pedacinhos de arco na borda direita
    for (int i = 0; i < int(Parte::N); i++) {
        const float a = -27.f + 18.f * float(i);
        p.arco(C, C, 190, a - 6, a + 6, 7, tinta, i == int(parte) ? 1.f : .28f);
    }
    switch (parte) {
        case Parte::Dados:
            p.texto("Dados", C, 70, 17, tinta, .7f);
            texto_que_cabe(p, n.codigo, 126, 25, 262, tinta);
            texto_que_cabe(p, nome_arquetipo(pacote_.arquetipos[n.arquetipo].id), 172, 22, 290, tinta);
            p.texto(nome_nivel(n.nivel), C, 216, 22, tinta);
            pontos_nivel(p, n.nivel, 246, tinta);
            if (sobre.dias_vida >= 0) {
                char t[40];
                if (sobre.dias_vida == 0) std::snprintf(t, sizeof(t), "%s - 1º dia", nome_fase(0));
                else std::snprintf(t, sizeof(t), "%s - %d dia%s", nome_fase(sobre.dias_vida), sobre.dias_vida, sobre.dias_vida > 1 ? "s" : "");
                texto_que_cabe(p, t, 286, 20, 270, tinta);
            }
            p.texto(reg ? nome_tipo(reg->tipo) : "De teste", C, 326, 18, tinta, .7f);
            break;
        case Parte::Diario:
            p.texto("Diário", C, 70, 17, tinta, .7f);
            for (int i = 0; i < 4; i++) {  // brilho de nascimento
                const float a = float(i) * PI / 4, g = i % 2 ? 22.f : 42.f;
                const float dx = g * std::cos(a), dy = g * std::sin(a);
                p.risco(C - dx, 138 - dy, C + dx, 138 + dy, 7, tinta);
            }
            p.texto("Nasceu", C, 214, 28, tinta);
            if (sobre.dias >= 0) {
                char t[32] = "Hoje";
                if (sobre.dias == 1) std::snprintf(t, sizeof(t), "Ontem");
                if (sobre.dias > 1) std::snprintf(t, sizeof(t), "Há %d dias", sobre.dias);
                p.texto(t, C, 254, 19, tinta, .8f);
            }
            for (int i = 0; i < 3; i++) {  // marcos: cheio = já chegou
                static constexpr int MARCOS[3] = {7, 30, 100};
                const bool chegou = sobre.dias_vida >= MARCOS[i];
                const float x = C + 76.f * float(i - 1);
                char t[8];
                std::snprintf(t, sizeof(t), "%d", MARCOS[i]);
                if (chegou) p.disco(x, 314, 28, tinta);
                else p.anel(x, 314, 26, 4, tinta, .45f);
                p.texto(t, x, 314, 16, chegou ? f : tinta, chegou ? 1.f : .6f);
            }
            break;
        case Parte::Dono:
            p.texto("Dono", C, 70, 17, tinta, .7f);
            p.anel(C, 152, 26, 8, tinta);  // uma pessoa
            p.arco(C, 244, 50, 198, 342, 8, tinta);
            p.texto("Livre", C, 286, 30, tinta);
            break;
        case Parte::Ajustes: {
            p.texto("Ajustes", C, 70, 17, tinta, .7f);
            static const char* const NOMES[] = {"Silencioso", "Volume", "Toque", "Encontros"};
            static const char* const TOQUE[] = {"Leve", "Normal", "Firme"};
            for (int i = 0; i < int(Ajuste::N); i++) {
                const float y = Y_AJUSTE + PASSO_AJUSTE * float(i), x = C + 98;
                const float apagado = i == int(Ajuste::Volume) && sobre.silencioso ? .35f : 1.f;
                p.texto(NOMES[i], C - 55, y, 19, tinta, apagado);
                if (Ajuste(i) == Ajuste::Silencioso || Ajuste(i) == Ajuste::Encontros) {  // uma chavinha
                    const bool sim = Ajuste(i) == Ajuste::Silencioso ? sobre.silencioso : sobre.encontros;
                    p.risco(x - 14, y, x + 14, y, 30, tinta, sim ? 1.f : .3f);
                    p.disco(x + (sim ? 14.f : -14.f), y, 11, sim ? f : tinta);
                } else if (Ajuste(i) == Ajuste::Volume) {
                    for (int k = 0; k < VOLUMES; k++) {
                        const float xk = x + 13.f * float(k - 2), alto = 4.f + 5.f * float(k);
                        p.risco(xk, y + 12 - alto, xk, y + 12, 7, tinta, k < sobre.volume ? apagado : .25f);
                    }
                } else {
                    p.texto(TOQUE[sobre.toque], x, y, 15, tinta);
                }
            }
            p.texto("Wi-Fi", C, 314, 16, tinta, .4f);  // apagado: ainda não funciona
            texto_que_cabe(p, sobre.versao, 346, 13, 200, tinta, .8f);
            break;
        }
        case Parte::N: break;
    }
    return p;
}

}  // namespace telas
