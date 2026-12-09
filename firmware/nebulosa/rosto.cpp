// Rosto de um bichinho: ver rosto.h. Cada função aqui tem o nome da função do editor que ela
// traduz (editor/index.html da Nebulosa). Mudou lá, muda aqui; o teste no PC confere.
#include "rosto.h"

#include <cmath>

namespace nebulosa {

using desenho::Cor;
using desenho::Ponto;

namespace {

constexpr float TAU = 6.28318530718f;
constexpr float PI = 3.14159265359f;
constexpr int N_OLHO = 140;  // N do editor: pontos do olho procedural
constexpr float ERRO_CURVA = 0.03f;  // erro máximo ao trocar elipse por polígono (unidades)

inline float limitar(float v, float a, float b) { return v < a ? a : (v > b ? b : v); }
inline float maior(float a, float b) { return a > b ? a : b; }
inline float menor(float a, float b) { return a < b ? a : b; }
inline float sinal(float v) { return v > 0.f ? 1.f : (v < 0.f ? -1.f : 0.f); }
inline float arred(float v) { return std::floor(v + 0.5f); }  // Math.round do JavaScript

// Transformação 2D, como a do canvas (a c e / b d f).
struct Afim {
    float a = 1, b = 0, c = 0, d = 1, e = 0, f = 0;
    Ponto ap(float x, float y) const { return {a * x + c * y + e, b * x + d * y + f}; }
    Afim mover(float x, float y) const {
        Afim r = *this;
        r.e = a * x + c * y + e;
        r.f = b * x + d * y + f;
        return r;
    }
    Afim girar(float ang) const {
        const float co = std::cos(ang), si = std::sin(ang);
        Afim r = *this;
        r.a = a * co + c * si;
        r.b = b * co + d * si;
        r.c = -a * si + c * co;
        r.d = -b * si + d * co;
        return r;
    }
    Afim escalar(float s) const {
        Afim r = *this;
        r.a *= s;
        r.b *= s;
        r.c *= s;
        r.d *= s;
        return r;
    }
    Afim escalar(float sx, float sy) const {
        Afim r = *this;
        r.a *= sx;
        r.b *= sx;
        r.c *= sy;
        r.d *= sy;
        return r;
    }
    float escala() const { return std::sqrt(std::fabs(a * d - b * c)); }
};

const Corpo PARADO;
// squish() do editor: leva a parte para o lugar da física e amassa na direção da batida.
Afim espremer(const Afim& T, float x, float y, const Corpo& el) {
    Afim r = T.mover(x + el.x, y + el.y);
    if (el.sq != 0.f) r = r.girar(el.na).escalar(1 - el.sq * .35f, 1 + el.sq * .25f).girar(-el.na);
    return r;
}

// Os eixos com nome, para o código ficar parecido com o do editor.
struct V {
    float eyeW, eyeH, eyeGap, eyeY, eyeRound, eyeTilt, open, happy, amp, freq, spike, flow, pupil,
        slit, gazeX, gazeY, mouthW, mouthOpen, mouthSmile, mouthY, third, blush, phase;
};
static_assert(sizeof(V) == sizeof(float) * (N_EIXOS + 1), "V precisa ter os eixos na ordem do rig");

V para_v(const float* e, float fase) {
    V v;
    float* p = &v.eyeW;
    for (int i = 0; i < N_EIXOS; i++) p[i] = e[i];
    v.phase = fase;
    return v;
}

// ---------- efeitos das formas (fxNoise / fxPts) ----------
// Aplica os efeitos da forma `f` aos pontos P (PONTOS_FORMA). `forca` multiplica a intensidade.
// Devolve P mesmo se não houver efeito; senão escreve em `saida` e devolve `saida`.
const Ponto* fx_pts(const Ponto* P, const Forma& f, float t0, float forca, Ponto* saida) {
    if (f.n_fx <= 0) return P;
    const int n = PONTOS_FORMA;
    const Fx* fx = f.fx;
    const int nfx = f.n_fx;
    for (int j = 0; j < nfx; j++) {
        if (fx[j].tipo == FX_PIXEL && fx[j].fps > 0) {
            t0 = std::floor(t0 * fx[j].fps) / fx[j].fps;
            break;
        }
    }
    float cx = 0, cy = 0;
    for (int i = 0; i < n; i++) {
        cx += P[i].x;
        cy += P[i].y;
    }
    cx /= n;
    cy /= n;
    float ang = 0, sqx = 1, sqy = 1, melt = 0, meltV = 0, pix = 0, pixO = 0;
    bool jel = false;
    float jel_a = 0, jel_phi = 0;
    for (int j = 0; j < nfx; j++) {
        const Fx& e = fx[j];
        const float amp = e.amp * forca;
        const float t = t0 + e.fase;
        switch (e.tipo) {
            case FX_BALANCO: ang += amp * std::sin(e.vel * t); break;
            case FX_GIRAR: ang += e.vel * t; break;
            case FX_SQUASH: {
                const float s = std::sin(e.vel * t) * amp;
                sqx *= 1 + s;
                sqy *= 1 - s;
                break;
            }
            case FX_GELATINA:
                jel = true;
                jel_a = amp * std::sin(e.vel * t * 1.7f);
                jel_phi = e.vel * t * .5f;
                break;
            case FX_DERRETER:
                melt += amp;
                meltV = e.vel;
                break;
            case FX_PIXEL:
                pix = maior(.01f, e.passo * (1 + amp * std::sin(e.vel * t)));
                pixO = std::fmod(e.desloc * t * .5f, pix);
                break;
            default: break;
        }
    }
    // Ruído e tremido: os três senos de fx_ruido em th = i/n * TAU andam por rotação, ponto a
    // ponto (sin(a + passo) a partir de sin a e cos a), em vez de 3 senos por ponto. Mesma conta.
    struct Osc {
        float s, c, ds, dc;
    };
    Osc osc[MAX_FX][3];
    for (int j = 0; j < nfx; j++) {
        const Fx& e = fx[j];
        if (e.tipo != FX_RUIDO && e.tipo != FX_TREMIDO) continue;
        const float t = t0 + e.fase;
        const float ph = e.tipo == FX_RUIDO ? t * e.vel : std::floor(t * e.fps) * 2.17f;
        const float k[3] = {maior(1.f, arred(2 * e.escala)), maior(1.f, arred(3 * e.escala)),
                            maior(1.f, arred(5 * e.escala))};
        const float a[3] = {ph * 1.3f + 1.1f, -ph * .9f + 2.7f, ph * 1.7f + .4f};
        for (int q = 0; q < 3; q++) {
            const float passo = k[q] * TAU / n;
            osc[j][q] = {std::sin(a[q]), std::cos(a[q]), std::sin(passo), std::cos(passo)};
        }
    }
    const float co = std::cos(ang), si = std::sin(ang);
    for (int i = 0; i < n; i++) {
        const float th = float(i) / n * TAU;
        const float dx0 = P[i].x - cx, dy0 = P[i].y - cy;
        float r = std::sqrt(dx0 * dx0 + dy0 * dy0);
        if (r == 0.f) r = 1e-6f;
        const float nx = dx0 / r, ny = dy0 / r;
        float d = 0;
        for (int j = 0; j < nfx; j++) {
            const Fx& e = fx[j];
            const float amp = e.amp * forca;
            const float t = t0 + e.fase;
            const float F = arred(e.freq != 0.f ? e.freq : 1.f);
            const float ph = F * th + e.vel * t;
            switch (e.tipo) {
                case FX_ONDA: d += amp * std::sin(ph); break;
                case FX_ESPINHOS: {
                    const float s = std::sin(ph);
                    d += amp * (std::pow((s + 1) / 2, 6.f) * 2 - .3f);
                    break;
                }
                case FX_SERRA: {
                    const float u = ph / TAU;
                    d += amp * (2 * (u - std::floor(u)) - 1);
                    break;
                }
                case FX_QUADRADA: d += amp * std::tanh(std::sin(ph) * 8); break;
                case FX_TRIANGULO: d += amp * (2 / PI) * std::asin(std::sin(ph)); break;
                case FX_BOLHA: {
                    float a = th - (-PI / 2 + e.vel * t);
                    a = std::atan2(std::sin(a), std::cos(a));
                    d += amp * std::exp(-(a * a) / (2 * e.larg * e.larg));
                    break;
                }
                case FX_RUIDO:
                case FX_TREMIDO: {
                    Osc* o = osc[j];
                    d += amp * (o[0].s * .6f + o[1].s * .4f + o[2].s * .25f) / 1.25f;
                    for (int q = 0; q < 3; q++) {  // anda para o próximo ponto
                        const float s2 = o[q].s * o[q].dc + o[q].c * o[q].ds;
                        o[q].c = o[q].c * o[q].dc - o[q].s * o[q].ds;
                        o[q].s = s2;
                    }
                    break;
                }
                case FX_PULSO: d += r * amp * std::sin(e.vel * t); break;
                default: break;
            }
        }
        float x = (dx0 + nx * d) * sqx, y = (dy0 + ny * d) * sqy;
        if (jel) {
            const float ca = std::cos(jel_phi), sa = std::sin(jel_phi);
            const float u = x * ca + y * sa, w = -x * sa + y * ca;
            x = (u * (1 + jel_a)) * ca - (w * (1 - jel_a)) * sa;
            y = (u * (1 + jel_a)) * sa + (w * (1 - jel_a)) * ca;
        }
        if (melt != 0.f && ny > 0) y += melt * ny * ny * ny * r * (1 + .5f * std::sin(5 * th + meltV * t0));
        float X = cx + x * co - y * si, Y = cy + x * si + y * co;
        if (pix != 0.f) {
            X = arred((X - pixO) / pix) * pix + pixO;
            Y = arred((Y - pixO) / pix) * pix + pixO;
        }
        saida[i] = {X, Y};
    }
    return saida;
}

// ---------- contornos procedurais ----------
float onda(float t, float f, float ph, float sp) {  // wave
    const float s = std::sin(f * t + ph);
    const float sh = std::pow((s + 1) / 2, 5.f) * 2.2f - .35f;
    return s + (sh - s) * sp;
}

// Um ponto do contorno do olho no ângulo th (eyePath / eyePoints).
Ponto ponto_olho(const V& v, float sc, float op, float round, float t, float th) {
    const float a = v.eyeW * sc, b = v.eyeH * sc, e = 2 / maior(2.f, round), amp = maior(0.f, v.amp),
                fq = maior(1.f, v.freq), f0 = std::floor(fq), fr = fq - f0, ph = t * v.flow + v.phase,
                hp = limitar(v.happy, 0, 1), sp = limitar(v.spike, 0, 1);
    const float co = std::cos(th), si = std::sin(th);
    float x = a * sinal(co) * std::pow(std::fabs(co), e), y = b * sinal(si) * std::pow(std::fabs(si), e);
    const float w = onda(th, f0, ph, sp) * (1 - fr) + onda(th, f0 + 1, ph, sp) * fr, m = 1 + amp * w;
    x *= m;
    y *= m * op;
    if (y > 0) y *= 1 - 1.75f * hp;
    return {x, y};
}

class Pintor {
public:
    Pintor(Cena& c, const Bichinho& b, const EstadoRosto& e, bool exato) : c_(c), b_(b), e_(e), exato_(exato) {}

    void elipse(const Afim& T, float x, float y, float rx, float ry) {
        const float r = maior(rx, ry) * T.escala();
        const float passo = r > ERRO_CURVA ? 2 * std::acos(maior(-1.f, 1 - ERRO_CURVA / r)) : PI / 2;
        int n = int(std::ceil(TAU / passo));
        if (n < 4) n = 4;
        for (int i = 0; i < n; i++) {
            const float a = TAU * i / n;
            const Ponto p = T.ap(x + rx * std::cos(a), y + ry * std::sin(a));
            c_.ponto(p.x, p.y);
        }
        c_.fechar_contorno(true);
    }

    // Caminho fechado com os pontos já prontos (em coordenadas locais).
    int poligono(const Afim& T, const Ponto* p, int n) {
        for (int i = 0; i < n; i++) {
            const Ponto q = T.ap(p[i].x, p[i].y);
            c_.ponto(q.x, q.y);
        }
        c_.fechar_contorno(true);
        return c_.fechar_caminho();
    }

    // eye(): mode 0 = 'both', 1 = 'eye', 2 = 'pupil'.
    void olho(const Afim& base, float x, float y, int side, const V& v, Cor pc, float sc, float op,
              float round, float t, const Morph* m, float bm, const Morph* pm, int mode,
              const float* po = nullptr) {
        const Afim T = base.mover(x, y).girar(-side * v.eyeTilt);
        const float s = T.escala();
        const bool cw = m && m->w > .002f && m->forma;
        bool stroked = false;
        int caminho_olho = -1;
        if (mode == 2) {
        } else if (cw) {
            const Forma& F = *m->forma;
            Ponto tmp[PONTOS_FORMA], pts[PONTOS_FORMA];
            const Ponto* C = fx_pts(side > 0 && F.espelhar ? m->pts_m : m->pts, F, t, e_.extras[FX_FORCA], tmp);
            const float ax = v.eyeW * sc, ay = v.eyeH * sc * bm, w = m->w;
            // Com a forma já inteira (w quase 1), o olho procedural não aparece: pula a conta
            // (a diferença fica abaixo de 0,02 unidade, um centésimo de pixel).
            const bool inteira = w >= 1.f - 1e-4f;
            for (int i = 0; i < PONTOS_FORMA; i++) {
                if (inteira) {
                    pts[i] = {C[i].x * ax, C[i].y * ay};
                    continue;
                }
                const Ponto P = ponto_olho(v, sc, op, round, t, -PI / 2 + float(i) / PONTOS_FORMA * TAU);
                pts[i] = {P.x + (C[i].x * ax - P.x) * w, P.y + (C[i].y * ay - P.y) * w};
            }
            caminho_olho = poligono(T, pts, PONTOS_FORMA);
            if (F.traco_estilo && w > .5f) {
                stroked = true;
                c_.tracar(caminho_olho, maior(.5f, F.traco * menor(ax, v.eyeH * sc)) * s, false, b_.olho);
            } else {
                c_.preencher(caminho_olho, b_.olho);
            }
        } else {
            for (int i = 0; i < N_OLHO; i++) {  // eyePath: o ponto N repete o 0
                const Ponto P = ponto_olho(v, sc, op, round, t, float(i) / N_OLHO * TAU);
                const Ponto q = T.ap(P.x, P.y);
                c_.ponto(q.x, q.y);
            }
            c_.fechar_contorno(true);
            caminho_olho = c_.fechar_caminho();
            c_.preencher(caminho_olho, b_.olho);
        }
        if (mode == 1) return;
        const float vis = mode == 2 ? limitar((op - .12f) / .3f, 0, 1) *
                                          (1 - limitar((limitar(v.happy, 0, 1) - .3f) / .4f, 0, 1))
                                    : 1.f;
        const float pa = (cw ? 1 - m->w * (m->forma->pupila ? 0 : 1) : 1) * vis;
        if (pa <= .02f) return;
        const int recorte = (!stroked && mode == 0) ? caminho_olho : -1;
        const float a = v.eyeW * sc, b = v.eyeH * sc * maior(op, .2f),
                    pr = limitar(v.pupil, .08f, .95f) * menor(v.eyeW, v.eyeH) * sc,
                    rx = pr * limitar(v.slit, .2f, 1), ry = pr;
        float px = limitar(v.gazeX, -1, 1) * maior(0.f, a - rx) * .8f,
              py = limitar(v.gazeY, -1, 1) * maior(0.f, b - ry) * .8f;
        if (po) {  // física: a pupila rola, sem sair do olho
            px += po[0];
            py += po[1];
            const float ax = maior(1, a - rx), by = maior(1, b - ry), nn = (px / ax) * (px / ax) + (py / by) * (py / by);
            if (nn > 1) {
                const float f = 1 / std::sqrt(nn);
                px *= f;
                py *= f;
            }
        }
        if (pm && pm->w > .002f && pm->forma) {
            const Forma& F = *pm->forma;
            Ponto tmp[PONTOS_FORMA], pts[PONTOS_FORMA];
            const Ponto* C = fx_pts(side > 0 && F.espelhar ? pm->pts_m : pm->pts, F, t, e_.extras[FX_FORCA], tmp);
            const float w = pm->w;
            for (int i = 0; i < PONTOS_FORMA; i++) {
                const float th = -PI / 2 + float(i) / PONTOS_FORMA * TAU;
                const float ex = rx * std::cos(th), ey = ry * std::sin(th);
                pts[i] = {px + ex + (C[i].x * pr - ex) * w, py + ey + (C[i].y * pr - ey) * w};
            }
            const int cam = poligono(T, pts, PONTOS_FORMA);
            if (F.traco_estilo && w > .5f)
                c_.tracar(cam, maior(1.5f, F.traco * pr) * s, false, pc, pa, recorte);
            else
                c_.preencher(cam, pc, pa, recorte);
        } else {
            elipse(T, px, py, rx, ry);
            c_.preencher(c_.fechar_caminho(), pc, pa, recorte);
        }
    }

    // mouth()
    void boca(const Afim& base, float x, float y, const V& v, int shape, const Morph* m, float t) {
        const Afim T = base.mover(x, y);
        const float s = T.escala();
        if (m && m->w > .002f && m->forma) {
            const Forma& F = *m->forma;
            // mouthPoints
            float w = maior(2.f, v.mouthW), h = maior(1.5f, w * maior(0.f, v.mouthOpen));
            const float sm = limitar(v.mouthSmile, -1, 1);
            if (shape == 1) {
                w *= 1.5f;
                h *= .6f;
            }
            Ponto tmp[PONTOS_FORMA], pts[PONTOS_FORMA];
            const Ponto* MP = fx_pts(m->pts, F, t, e_.extras[FX_FORCA], tmp);
            const float k = maior(4.f, v.mouthW) * 1.35f, mw = m->w;
            for (int i = 0; i < PONTOS_FORMA; i++) {
                const float th = -PI / 2 + float(i) / PONTOS_FORMA * TAU, co = std::cos(th), si = std::sin(th);
                const float xx = w * co * (shape == 2 ? 1 - .55f * maior(0.f, si) * maior(0.f, si) : 1);
                float yy = h * si + (-sm * w * .55f * (xx / w) * (xx / w) + sm * w * .2f);
                if (si > 0) yy += maior(0.f, sm) * h * .35f * si + (shape == 2 ? h * .45f * si * si * si * si : 0);
                pts[i] = {xx + (MP[i].x * k - xx) * mw, yy + (MP[i].y * k - yy) * mw};
            }
            const int cam = poligono(T, pts, PONTOS_FORMA);
            if (F.traco_estilo && mw > .5f)
                c_.tracar(cam, maior(.5f, F.traco * k) * s, false, b_.boca);
            else
                c_.preencher(cam, b_.boca);
            return;
        }
        float w = maior(2.f, v.mouthW), h = w * maior(0.f, v.mouthOpen);
        const float sm = limitar(v.mouthSmile, -1, 1);
        if (shape == 1) {
            w *= 1.5f;
            h *= .6f;
        }
        auto bend = [&](float xx) { return -sm * w * .55f * (xx / w) * (xx / w) + sm * w * .2f; };
        if (h < 2) {
            for (int i = 0; i <= 24; i++) {
                const float xx = -w + 2 * w * i / 24;
                const Ponto q = T.ap(xx, bend(xx));
                c_.ponto(q.x, q.y);
            }
            c_.fechar_contorno(false);
            c_.tracar(c_.fechar_caminho(), 4 * s, true, b_.boca);
        } else {
            for (int i = 0; i < 64; i++) {  // o ponto 64 repete o 0
                const float th = float(i) / 64 * TAU, co = std::cos(th), si = std::sin(th);
                const float xx = w * co * (shape == 2 ? 1 - .55f * maior(0.f, si) * maior(0.f, si) : 1);
                float yy = h * si + bend(xx);
                if (si > 0) yy += maior(0.f, sm) * h * .35f * si + (shape == 2 ? h * .45f * si * si * si * si : 0);
                const Ponto q = T.ap(xx, yy);
                c_.ponto(q.x, q.y);
            }
            c_.fechar_contorno(true);
            c_.preencher(c_.fechar_caminho(), b_.boca);
        }
    }

    // cheeks()
    void bochechas(const Afim& T, const V& v, const Morph* cm, float t, int recorte) {
        if (cm && !(cm->w > .002f && cm->forma)) cm = nullptr;
        const Bochecha& ck = b_.bochecha;
        const float bl = limitar(v.blush, 0, 1), r = ck.tamanho * (.82f + .36f * bl),
                    a = ck.angulo * PI / 180, d = 206 + ck.fora;
        const EstadoFisica* FS = e_.fisica;
        for (int sd = -1; sd <= 1; sd += 2) {
            const float* o = FS ? (sd < 0 ? FS->CL : FS->CR) : nullptr;
            const float x = 206 + sd * std::cos(a) * d + (o ? o[0] : 0), y = 206 + std::sin(a) * d + (o ? o[1] : 0);
            const Cor cor = sd < 0 ? ck.cor : ck.cor2;
            if (cm) {
                const Forma& F = *cm->forma;
                Ponto tmp[PONTOS_FORMA], pts[PONTOS_FORMA];
                const Ponto* C = fx_pts(sd < 0 && F.espelhar ? cm->pts_m : cm->pts, F, t, e_.extras[FX_FORCA], tmp);
                const float w = cm->w;
                for (int i = 0; i < PONTOS_FORMA; i++) {
                    const float th = -PI / 2 + float(i) / PONTOS_FORMA * TAU;
                    const float ex = r * std::cos(th), ey = r * std::sin(th);
                    pts[i] = {x + ex + (C[i].x * r - ex) * w, y + ey + (C[i].y * r - ey) * w};
                }
                c_.preencher(poligono(T, pts, PONTOS_FORMA), cor, 1.f, recorte);
                continue;
            }
            if (ck.forma == 0)
                elipse(T, x, y, r, r);
            else if (ck.forma == 1)
                elipse(T, x, y, r * 1.1f, r * .92f);
            else
                elipse(T, x, y, r * .92f, r * 1.08f);
            c_.preencher(c_.fechar_caminho(), cor, 1.f, recorte);
        }
    }

    // faceAt() (sem física) + moverRosto()
    void rosto() {
        const EstadoRosto& e = e_;
        V v = para_v(e.v, b_.fase);
        const float* X = e.extras;
        Afim D;  // dança por fora (balanço); unidades do rosto, a escala para pixels fica no Quadro
        if (e.balanco_y != 0.f || e.balanco_giro != 0.f)
            D = D.mover(206, 206 + e.balanco_y).girar(e.balanco_giro).mover(-206, -206);
        const bool move = std::fabs(X[FACE_X]) + std::fabs(X[FACE_Y]) + std::fabs(X[FACE_S] - 1) +
                              std::fabs(X[FACE_R]) >= 1e-3f;
        Afim P;  // movimento da pose (o recorte das bochechas acompanha este, como no editor)
        if (move) P = P.mover(206 + X[FACE_X], 206 + X[FACE_Y]).girar(X[FACE_R]).escalar(X[FACE_S]).mover(-206, -206);
        const Afim T = move ? D.mover(206 + X[FACE_X], 206 + X[FACE_Y]).girar(X[FACE_R]).escalar(X[FACE_S]).mover(-206, -206)
                            : D;
        const float t = e.t, bm = e.piscada;
        const float cx = 206, cy = 206 + e.respiro, op = limitar(v.open, 0, 1.2f) * bm;
        // bochechas recortadas pelo círculo da tela; sem mover o rosto, os cantos pretos já fazem isso
        int recorte = -1;
        if (move || exato_) {
            elipse(P, 206, 206, 206, 206);
            recorte = c_.fechar_caminho();
        }
        bochechas(T, v, e.morph[SLOT_BOCHECHA], t, recorte);
        const Morph* mo = e.morph[SLOT_OLHO];
        if (mo && mo->forma) {
            const float gm = 1 + (mo->forma->gap - 1) * mo->w;
            if (gm != 1.f) v.eyeGap *= gm;
        }
        const EstadoFisica* F = e.fisica;
        const Corpo &PL = F ? F->L : PARADO, &PR = F ? F->R : PARADO, &PM = F ? F->M : PARADO;
        const float* pL = F ? F->pL : nullptr;
        const float* pR = F ? F->pR : nullptr;
        boca(espremer(T, cx, cy + v.mouthY, PM), 0, 0, v, b_.forma_boca, e.morph[SLOT_BOCA], t);
        const Morph* mp = e.morph[SLOT_PUPILA];
        const float round_d = b_.olho_d_redondo > 0 ? b_.olho_d_redondo : v.eyeRound;
        auto olhos = [&](int mode) {
            if (b_.ciclope) {
                V vc = v;
                vc.eyeTilt = 0;
                olho(espremer(T, cx, cy + v.eyeY + 6, PL), 0, 0, 1, vc, b_.pupila, 1.6f, op, v.eyeRound, t, mo, bm, mp,
                     mode, pL);
            } else {
                olho(espremer(T, cx - v.eyeGap / 2, cy + v.eyeY, PL), 0, 0, -1, v, b_.pupila, 1, op, v.eyeRound, t, mo,
                     bm, mp, mode, pL);
                olho(espremer(T, cx + v.eyeGap / 2, cy + v.eyeY, PR), 0, 0, 1, v,
                     b_.tem_pupila2 ? b_.pupila2 : b_.pupila, b_.olho_d_escala, op, round_d, t, mo, bm, mp, mode, pR);
            }
        };
        olhos(1);
        if (b_.terceiro) {
            V tv = v;
            tv.eyeTilt = 0;
            tv.happy = 0;
            tv.amp = v.amp * .5f;
            tv.gazeX = v.gazeX * .5f;
            const float top = b_.ciclope ? v.eyeH * 1.6f : v.eyeH;
            const float mx = b_.ciclope ? PL.x : (PL.x + PR.x) / 2, my = b_.ciclope ? PL.y : (PL.y + PR.y) / 2;
            olho(T, cx + mx, cy + my + v.eyeY - top * .95f - 26, 1, tv, b_.fav, .42f,
                 maior(.03f, limitar(v.third, 0, 1) * op), 2, t, nullptr, 1, nullptr, 0);
        }
        olhos(2);
    }

private:
    Cena& c_;
    const Bichinho& b_;
    const EstadoRosto& e_;
    const bool exato_;
};

}  // namespace

// ---------- Cena ----------
void Cena::limpar() {
    n_pontos_ = n_contornos_ = n_caminhos_ = n_formas_ = 0;
    inicio_contorno_ = inicio_caminho_ = 0;
    estourou_ = false;
}

void Cena::ponto(float x, float y) {
    if (n_pontos_ >= MAX_PONTOS) {
        estourou_ = true;
        return;
    }
    pontos_[n_pontos_++] = {x, y};
}

void Cena::fechar_contorno(bool fechado) {
    const int n = n_pontos_ - inicio_contorno_;
    if (n >= 2 && n_contornos_ < MAX_CONTORNOS) {
        contornos_[n_contornos_++] = {pontos_ + inicio_contorno_, n, fechado};
    } else if (n >= 2) {
        estourou_ = true;
    }
    inicio_contorno_ = n_pontos_;
}

int Cena::fechar_caminho() {
    if (n_caminhos_ >= MAX_CAMINHOS) {
        estourou_ = true;
        return MAX_CAMINHOS - 1;
    }
    caminhos_[n_caminhos_] = {uint16_t(inicio_caminho_), uint16_t(n_contornos_ - inicio_caminho_)};
    inicio_caminho_ = n_contornos_;
    return n_caminhos_++;
}

void Cena::preencher(int caminho, Cor cor, float alfa, int recorte) {
    if (n_formas_ >= MAX_FORMAS) {
        estourou_ = true;
        return;
    }
    desenho::Forma& f = formas_[n_formas_++];
    f.tipo = desenho::Tipo::Preencher;
    f.caminho = uint16_t(caminho);
    f.cor = cor;
    f.alfa = alfa;
    f.largura = 0;
    f.ponta_redonda = false;
    f.n_recortes = recorte >= 0 ? 1 : 0;
    f.recortes[0] = int16_t(recorte);
    f.recortes[1] = -1;
}

void Cena::tracar(int caminho, float largura, bool ponta_redonda, Cor cor, float alfa, int recorte) {
    preencher(caminho, cor, alfa, recorte);
    if (estourou_) return;
    desenho::Forma& f = formas_[n_formas_ - 1];
    f.tipo = desenho::Tipo::Traco;
    f.largura = largura;
    f.ponta_redonda = ponta_redonda;
}

// ---------- rosto ----------
void aplicar_pose(const float base[N_EIXOS], const float d[N_EIXOS], float exag, float saida[N_EIXOS]) {
    for (int k = 0; k < N_EIXOS; k++) {
        float o = base[k];
        if (d && d[k] != 0.f) {  // o editor só mexe nos eixos que a pose tem
            const RegraEixo& R = RIG[k];
            o = R.multiplica ? base[k] * (1 + d[k] * exag) : base[k] + d[k] * exag;
            if (R.tem_limite) o = limitar(o, R.minimo, R.maximo);
        }
        saida[k] = o;
    }
}

void montar_rosto(Cena& cena, const Bichinho& b, const EstadoRosto& e, bool exato) {
    cena.limpar();
    cena.fundo = b.fundo;
    Pintor(cena, b, e, exato).rosto();
}

}  // namespace nebulosa
