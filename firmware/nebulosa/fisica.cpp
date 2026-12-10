#include "fisica.h"

#include <cmath>

namespace nebulosa {

namespace {
constexpr float PI = 3.14159265358979f;
constexpr float TAU = 2 * PI;
inline float limitar(float v, float a, float b) { return v < a ? a : (v > b ? b : v); }
inline float maior(float a, float b) { return a > b ? a : b; }
inline float menor(float a, float b) { return a < b ? a : b; }
}  // namespace

bool Fisica::em_repouso() const {
    const EstadoFisica& s = saida_;
    float soma = 0;
    for (const Corpo* c : {&s.L, &s.R, &s.M}) soma += std::fabs(c->x) + std::fabs(c->y) + c->sq;
    soma += std::fabs(s.pL[0]) + std::fabs(s.pL[1]) + std::fabs(s.pR[0]) + std::fabs(s.pR[1]);
    soma += std::fabs(s.CL[0]) + std::fabs(s.CL[1]) + std::fabs(s.CR[0]) + std::fabs(s.CR[1]);
    return soma < .05f;
}

void Fisica::passo(float dt, const float v[N_EIXOS], float tempo) {
    if (dt <= 0) return;
    const bool livre = livre_;
    if (livre) ultimo_livre_ = tempo;
    const float ramp = limitar((tempo - ultimo_livre_) / .9f, 0, 1);
    const float k = livre ? 0 : 30 + 150 * ramp, c = livre ? 0 : 2 * std::sqrt(k) * .95f, drag = livre ? ARRASTO_SOLTO : 3;
    const float inert = livre ? 1 : .12f, rest = .45f + .35f * b_.pers.mola;
    // Solto, a gravidade toda puxa (editor: GRAV_ON). Preso, só a inclinação (as molas seguram).
    const float gx = livre ? gx_ : ix_, gy = livre ? gy_ : iy_;
    const float alx = ax_, aly = ay_;

    // corpos: [nome, x, y, raio] no lugar de descanso
    struct Def {
        int i;
        float bx, by, r;
    } corpos[3];
    int n = 0;
    const float tam = maior(v[EYE_W], v[EYE_H]);
    if (b_.ciclope) {
        corpos[n++] = {0, 0, v[EYE_Y] + 6, tam * 1.6f * .9f};
    } else {
        corpos[n++] = {0, -v[EYE_GAP] / 2, v[EYE_Y], tam * .9f};
        corpos[n++] = {1, v[EYE_GAP] / 2, v[EYE_Y], tam * b_.olho_d_escala * .9f};
    }
    corpos[n++] = {2, 0, v[MOUTH_Y], maior(v[MOUTH_W] * 1.3f, 12)};
    for (int q = 0; q < n; q++) {
        Massa& m = massa_[corpos[q].i];
        if (!m.iniciada) m = {corpos[q].bx, corpos[q].by, 0, 0, 0, 0, true};
    }
    for (int q = 0; q < n; q++) {
        const Def& o = corpos[q];
        Massa& m = massa_[o.i];
        m.vx += (k * (o.bx - m.x) - c * m.vx - drag * m.vx + gx - alx * inert) * dt;
        m.vy += (k * (o.by - m.y) - c * m.vy - drag * m.vy + gy - aly * inert) * dt;
        m.x += m.vx * dt;
        m.y += m.vy * dt;
    }
    // batem um no outro (só soltos)
    for (int i = 0; i < n && livre; i++)
        for (int j = i + 1; j < n; j++) {
            Massa &A = massa_[corpos[i].i], &B = massa_[corpos[j].i];
            const float dx = B.x - A.x, dy = B.y - A.y;
            float d = std::hypot(dx, dy);
            if (d == 0) d = .01f;
            const float sobra = corpos[i].r + corpos[j].r - d;
            if (sobra <= 0) continue;
            const float nx = dx / d, ny = dy / d;
            A.x -= nx * sobra / 2, A.y -= ny * sobra / 2;
            B.x += nx * sobra / 2, B.y += ny * sobra / 2;
            const float rv = (B.vx - A.vx) * nx + (B.vy - A.vy) * ny;
            if (rv < 0) {
                const float jv = -(1 + rest) * rv / 2;
                A.vx -= jv * nx, A.vy -= jv * ny;
                B.vx += jv * nx, B.vy += jv * ny;
                const float h = limitar(-rv / 900, 0, .6f), ang = std::atan2(ny, nx);
                if (h > A.sq) A.sq = h, A.na = ang;
                if (h > B.sq) B.sq = h, B.na = ang;
            }
        }
    // presos pela moldura
    Corpo* saida[3] = {&saida_.L, &saida_.R, &saida_.M};
    for (int q = 0; q < n; q++) {
        const Def& o = corpos[q];
        Massa& m = massa_[o.i];
        const float d = std::hypot(m.x, m.y), lim = maior(maior(BORDA - o.r, std::hypot(o.bx, o.by)), 4);
        if (d > lim) {
            const float nx = m.x / d, ny = m.y / d;
            m.x = nx * lim, m.y = ny * lim;
            const float vn = m.vx * nx + m.vy * ny;
            if (vn > 0) {
                m.vx -= (1 + rest) * vn * nx;
                m.vy -= (1 + rest) * vn * ny;
                const float h = limitar(vn / 800, 0, .7f);
                if (h > m.sq) m.sq = h, m.na = std::atan2(ny, nx);
            }
        }
        m.sq *= std::exp(-dt * 8);
        Corpo& s = *saida[o.i];
        s.x = m.x - o.bx, s.y = m.y - o.by, s.sq = m.sq, s.na = m.na;
    }
    if (b_.ciclope) saida_.R = Corpo();

    // pupilas: rolam dentro do olho
    for (int q = 0; q < 2; q++) {
        const float sc = q == 0 ? (b_.ciclope ? 1.6f : 1) : b_.olho_d_escala;
        Pupila& p = pupila_[q];
        const float pr = limitar(v[PUPIL], .08f, .95f) * menor(v[EYE_W], v[EYE_H]) * sc;
        const float lim = maior(0, menor(v[EYE_W] * sc, v[EYE_H] * sc * limitar(v[OPEN], .2f, 1)) - pr) * .95f;
        const float kp = livre ? 0 : 40 + 160 * ramp, cp = livre ? 0 : 2 * std::sqrt(kp) * .9f, ip = livre ? 1 : .25f;
        const float dp = livre ? ARRASTO_PUPILA_SOLTA : 1.2f;
        p.vx += (-kp * p.x - cp * p.vx - dp * p.vx + gx - alx * ip) * dt;
        p.vy += (-kp * p.y - cp * p.vy - dp * p.vy + gy - aly * ip) * dt;
        p.x += p.vx * dt;
        p.y += p.vy * dt;
        const float d = std::hypot(p.x, p.y);
        if (d > lim && d > 0) {
            const float nx = p.x / d, ny = p.y / d;
            p.x = nx * lim, p.y = ny * lim;
            const float vn = p.vx * nx + p.vy * ny;
            if (vn > 0) p.vx -= 1.5f * vn * nx, p.vy -= 1.5f * vn * ny;
        }
        float* o = q == 0 ? saida_.pL : saida_.pR;
        o[0] = p.x, o[1] = p.y;
    }

    // bochechas: deslizam pela borda
    const Bochecha& ck = b_.bochecha;
    const float a0 = ck.angulo * PI / 180, dd = 206 + ck.fora, rr = ck.tamanho;
    const float th0s[2] = {PI - a0, a0};
    for (int q = 0; q < 2; q++) {
        Deslize& s = bochecha_[q];
        const float th0 = th0s[q];
        if (!s.iniciada) s = {th0, 0, true};
        const float tx = -std::sin(s.th), ty = std::cos(s.th);
        const float Ft = (gx - alx * inert) * tx + (gy - aly * inert) * ty;
        float dth = s.th - th0;
        while (dth > PI) dth -= TAU;
        while (dth < -PI) dth += TAU;
        const float kc = livre ? 0 : (30 + 150 * ramp) * .6f;
        s.w += (Ft / dd - kc * dth - (livre ? ARRASTO_BOCHECHA_SOLTA : 2 * std::sqrt(kc + 1) * .9f) * s.w) * dt;
        s.th += s.w * dt;
    }
    if (livre) {  // uma não passa pela outra
        Deslize &L = bochecha_[0], &R = bochecha_[1];
        float d = R.th - L.th;
        while (d > PI) d -= TAU;
        while (d < -PI) d += TAU;
        const float minimo = 2 * rr * .85f / dd;
        if (std::fabs(d) < minimo) {
            const float sg = d < 0 ? -1.f : 1.f;
            const float empurra = (minimo - std::fabs(d)) / 2 * sg;
            R.th += empurra, L.th -= empurra;
            const float wv = R.w - L.w;
            if (wv * sg < 0) R.w -= wv * .8f, L.w += wv * .8f;
        }
    }
    for (int q = 0; q < 2; q++) {
        float* o = q == 0 ? saida_.CL : saida_.CR;
        o[0] = dd * (std::cos(bochecha_[q].th) - std::cos(th0s[q]));
        o[1] = dd * (std::sin(bochecha_[q].th) - std::sin(th0s[q]));
    }
}

}  // namespace nebulosa
