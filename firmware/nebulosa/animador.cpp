// Animador: ver animador.h. Os números vêm da classe Face, de repousoDeltas e de frame()
// do editor Nebulosa (editor/index.html).
#include "animador.h"

#include <cmath>
#include <cstring>

namespace nebulosa {

namespace {

constexpr float TAU = 6.28318530718f;
constexpr float PI = 3.14159265359f;

// REPOUSO_MAPA do editor: que eixos cada repouso mexe, em cada lugar, e quanto.
struct Mexe {
    int8_t eixo;
    float amp;
};
struct Repouso3 {
    Mexe m[2];
};
// [lugar][repouso - 1] (respirar, flutuar, balançar); eixo -1 = nada
constexpr Repouso3 MAPA[N_SLOTS][3] = {
    {{{{EYE_W, .1f}, {EYE_H, .1f}}}, {{{EYE_Y, 6}, {-1, 0}}}, {{{EYE_TILT, .2f}, {-1, 0}}}},  // olho
    {{{{MOUTH_W, .12f}, {-1, 0}}}, {{{MOUTH_Y, 5}, {-1, 0}}}, {{{-1, 0}, {-1, 0}}}},          // boca
    {{{{PUPIL, .15f}, {-1, 0}}}, {{{GAZE_Y, .35f}, {-1, 0}}}, {{{GAZE_X, .35f}, {-1, 0}}}},   // pupila
    {{{{BLUSH, .2f}, {-1, 0}}}, {{{-1, 0}, {-1, 0}}}, {{{-1, 0}, {-1, 0}}}},                  // bochecha
};

}  // namespace

Animador::Animador(const Bichinho& b, uint32_t semente) : b_(b), fisica_(b), sorteio_(semente ? semente : 1) {
    piscar_.prox = 1 + sortear() * 3;
    for (float& f : fase_) f = sortear() * TAU;
    int neutro = achar_pose("neutro");
    pose_ = neutro >= 0 ? neutro : 0;
    // snap(): começa já na pose, parado, com as formas inteiras
    float T[N_EIXOS];
    alvo(T);
    for (int k = 0; k < N_EIXOS; k++) mola_[k] = {T[k], 0.f};
    passo_formas(10.f);
}

float Animador::sortear() {
    uint32_t x = sorteio_;  // xorshift32
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    sorteio_ = x;
    return float(x >> 8) * (1.f / 16777216.f);
}

int Animador::achar_pose(const char* id) const {
    for (int i = 0; i < b_.n_poses; i++)
        if (std::strcmp(b_.poses[i].id, id) == 0) return i;
    return -1;
}

void Animador::piscar_agora(float duracao) {
    piscar_.inicio = tempo_;
    piscar_.dur = duracao > 0.f ? duracao : .17f / std::sqrt(b_.pers.tempo);
    if (piscar_.prox < tempo_ + piscar_.dur + .3f) piscar_.prox = tempo_ + piscar_.dur + .3f;
}

void Animador::olhar_para(float x, float y, float segundos) {
    olhar_.x = x;
    olhar_.y = y;
    olhar_.ate = tempo_ + segundos;
}

void Animador::escolher_pose(int i) {
    if (i >= 0 && i < b_.n_poses) pose_ = i;
}

// target(): a pose mais o repouso das formas, aplicada ao rosto neutro.
void Animador::alvo(float T[N_EIXOS]) const {
    const Pose& p = b_.poses[pose_];
    float d[N_EIXOS];
    for (int k = 0; k < N_EIXOS; k++) d[k] = p.d[k];
    // repousoDeltas()
    for (int sl = 0; sl < N_SLOTS; sl++) {
        const int id = p.formas[sl];
        if (id < 0 || id >= b_.n_formas) continue;
        const Forma& F = b_.formas[id];
        if (F.repouso <= REPOUSO_NENHUM || F.repouso > REPOUSO_BALANCAR) continue;
        const Repouso3& R = MAPA[sl][F.repouso - 1];
        const float a = F.repouso_amp,
                    w = std::sin(tempo_ * TAU * .35f * (b_.pers.tempo != 0.f ? b_.pers.tempo : 1.f) + sl * 1.7f);
        for (const Mexe& m : R.m)
            if (m.eixo >= 0) d[m.eixo] += m.amp * a * w;
    }
    aplicar_pose(b_.base, d, b_.pers.exag, T);
}

// morphStep(): as formas de cada lugar vão virando as da pose.
void Animador::passo_formas(float dt) {
    const float r = 1 - std::exp(-dt * 11 * b_.pers.tempo);
    const Pose& p = b_.poses[pose_];
    for (int sl = 0; sl < N_SLOTS; sl++) {
        Morph& m = morph_[sl];
        const int id = p.formas[sl];
        if (id >= 0 && id < b_.n_formas) {
            const Forma& S = b_.formas[id];
            if (!m.ativo) {
                m.ativo = true;
                m.w = 0;
                std::memcpy(m.pts, S.pts, sizeof(m.pts));
                std::memcpy(m.pts_m, S.pts_m, sizeof(m.pts_m));
            }
            for (int i = 0; i < PONTOS_FORMA; i++) {
                m.pts[i].x += (S.pts[i].x - m.pts[i].x) * r;
                m.pts[i].y += (S.pts[i].y - m.pts[i].y) * r;
                m.pts_m[i].x += (S.pts_m[i].x - m.pts_m[i].x) * r;
                m.pts_m[i].y += (S.pts_m[i].y - m.pts_m[i].y) * r;
            }
            m.forma = &S;
            m.w += (1 - m.w) * r;
        } else if (m.ativo) {
            m.w += (0 - m.w) * r;
            if (m.w < .002f) {
                m.ativo = false;
                m.forma = nullptr;
            }
        }
    }
}

void Animador::passo(float dt) {
    if (dt > .05f) dt = .05f;
    if (dt <= 0.f) return;
    tempo_ += dt;
    const float t = tempo_;
    const Personalidade& P = b_.pers;
    // extras da pose (rosto inteiro), suavizados
    {
        const float* d = b_.poses[pose_].extras;
        const float ex = P.exag;
        float X[N_EXTRAS] = {d[FACE_X] * ex, d[FACE_Y] * ex, std::fmax(.2f, 1 + d[FACE_S] * ex), d[FACE_R] * ex,
                             std::fmax(0.f, 1 + d[FX_FORCA] * ex)};
        const float a = 1 - std::exp(-dt * 12);
        for (int k = 0; k < N_EXTRAS; k++) extras_[k] += (X[k] - extras_[k]) * a;
    }
    // Face.step()
    passo_formas(dt);
    float T[N_EIXOS];
    alvo(T);
    const float r = P.restless;
    if (r != 0.f && t > sacada_.prox) {
        sacada_.x = (sortear() - .5f) * 1.5f * r;
        sacada_.y = (sortear() - .5f) * .9f * r;
        sacada_.prox = t + (.5f + sortear() * 2.6f) / (.35f + r);
    }
    if (r == 0.f) sacada_.x = sacada_.y = 0;
    const float wx = (std::sin(t * .37f + fase_[0]) * .6f + std::sin(t * 1.13f + fase_[1]) * .4f) * r * .25f,
                wy = std::sin(t * .51f + fase_[2]) * r * .15f;
    if (t < olhar_.ate) {  // como o gaze do editor (seguir o mouse): troca o olhar
        T[GAZE_X] = olhar_.x;
        T[GAZE_Y] = olhar_.y;
    } else {
        T[GAZE_X] += sacada_.x + wx;
        T[GAZE_Y] += sacada_.y + wy;
    }
    const float k0 = 170 * P.tempo * P.tempo;
    for (int k = 0; k < N_EIXOS; k++) {
        Mola& s = mola_[k];
        const float k1 = (k == GAZE_X || k == GAZE_Y) ? k0 * 2.6f : k0;
        const float c = 2 * std::sqrt(k1) * (1 - .82f * P.mola);
        s.v += (k1 * (T[k] - s.x) - c * s.v) * dt;
        s.x += s.v * dt;
    }
    if (t > piscar_.prox) {
        piscar_.inicio = t;
        piscar_.dur = .17f / std::sqrt(P.tempo);
        const bool de_novo = !piscar_.de_novo && sortear() < .12f + .3f * r;
        piscar_.de_novo = de_novo;
        piscar_.prox = t + piscar_.dur +
                       (de_novo ? .12f : -std::log(1 - sortear()) * (7 - 5.6f * P.blink) * .7f + .6f);
    }
    if (com_fisica_) {  // editor: 3 passinhos de física por quadro
        float v[N_EIXOS];
        for (int k = 0; k < N_EIXOS; k++) v[k] = mola_[k].x;
        for (int i = 0; i < 3; i++) fisica_.passo(dt / 3, v, t);
    }
}

void Animador::dancar(float bpm, float batida, float segundos) {
    if (!dancando()) danca_.inicio = tempo_;
    danca_.bpm = bpm > 30.f ? bpm : 120.f;
    danca_.batida = batida;
    danca_.ate = tempo_ + segundos;
}

void Animador::montar(Cena& cena) const {
    EstadoRosto e;
    for (int k = 0; k < N_EIXOS; k++) e.v[k] = mola_[k].x;
    e.t = tempo_;
    const float p = (tempo_ - piscar_.inicio) / piscar_.dur;  // bm()
    e.piscada = p >= 0 && p <= 1 ? 1 - std::sin(PI * p) * .97f : 1.f;
    e.respiro = std::sin(tempo_ * TAU * .22f * b_.pers.tempo) * 2;
    for (int k = 0; k < N_EXTRAS; k++) e.extras[k] = extras_[k];
    for (int sl = 0; sl < N_SLOTS; sl++) e.morph[sl] = morph_[sl].ativo ? &morph_[sl] : nullptr;
    if (dancando()) {  // entra e sai em 0,3 s
        const float a = std::fmin(1.f, (tempo_ - danca_.inicio) / .3f) * std::fmin(1.f, (danca_.ate - tempo_) / .3f);
        const float f = (tempo_ - danca_.batida) * danca_.bpm / 60.f;  // batidas
        const float c = std::cos(PI * f);
        e.balanco_y = 14.f * c * c * a;               // desce na batida (quadrado de 412)
        e.balanco_giro = .07f * std::sin(PI * f) * a;  // inclina: um lado, o outro
    }
    if (com_fisica_ && !fisica_.em_repouso()) e.fisica = &fisica_.estado();
    montar_rosto(cena, b_, e);
}

}  // namespace nebulosa
