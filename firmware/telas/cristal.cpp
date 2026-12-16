#include "cristal.h"

#include <cmath>

namespace telas {

namespace {
using desenho::Cor;
using desenho::Ponto;

// O cristal tem altura 1 e fica em volta do zero, com y para baixo. A letra i é a face da frente.
constexpr Ponto T{0, -.5f}, B{0, .5f}, OE{-.28f, -.25f}, OD{.28f, -.25f}, QE{-.28f, .2f}, QD{.28f, .2f};
constexpr Ponto iOE{-.1f, -.17f}, iOD{.13f, -.17f}, iQE{-.1f, .13f}, iQD{.13f, .13f};
struct Face {
    Ponto p[4];
    int n;
    float luz;  // 1 = a cor; menos = escuro; mais = claro
};
constexpr Face FACES[] = {
    {{OE, QE, iQE, iOE}, 4, .68f}, {{iOE, iOD, iQD, iQE}, 4, 1.f}, {{iOD, OD, QD, iQD}, 4, .84f},
    {{T, OE, iOE}, 3, .9f},        {{T, iOE, iOD}, 3, 1.45f},      {{T, iOD, OD}, 3, 1.15f},
    {{QE, B, iQE}, 3, .5f},        {{iQE, iQD, B}, 3, .78f},       {{iQD, QD, B}, 3, .62f},
};
constexpr Face CONTORNO_E{{T, OE, QE, B}, 4, .7f}, CONTORNO_D{{T, OD, QD, B}, 4, 1.f};

Cor com_luz(Cor c, float l) {
    const auto f = [l](uint8_t v) {
        const float x = float(v);
        return uint8_t(l <= 1 ? x * l : x + (255 - x) * (l - 1));
    };
    return {f(c.r), f(c.g), f(c.b)};
}

// A parte da face que está abaixo da linha `nivel`.
void pintar(Papel& p, const Face& f, float x, float y, float h, float nivel, Cor cor) {
    Ponto q[6];
    int n = 0;
    for (int i = 0; i < f.n; i++) {
        const Ponto a = f.p[i], b = f.p[(i + 1) % f.n];
        if (a.y >= nivel) q[n++] = {x + a.x * h, y + a.y * h};
        if ((a.y >= nivel) != (b.y >= nivel)) {
            const float k = (nivel - a.y) / (b.y - a.y);
            q[n++] = {x + (a.x + (b.x - a.x) * k) * h, y + nivel * h};
        }
    }
    if (n >= 3) p.poligono(q, n, cor);
}

uint16_t trocar(uint16_t v) { return uint16_t(v << 8 | v >> 8); }
}  // namespace

Cor cor_da_essencia(jornada::Essencia t) {
    switch (t) {
        case jornada::Essencia::Rara: return {186, 120, 255};
        case jornada::Essencia::Lendaria: return {255, 196, 84};
        default: return {92, 200, 255};
    }
}

void cristal(Papel& p, float x, float y, float h, Cor cor, float fracao, bool simples) {
    const float nivel = .5f - (fracao < 0 ? 0 : fracao > 1 ? 1 : fracao);
    for (float n : {-1.f, nivel}) {  // primeiro o vidro vazio, depois a luz
        if (n >= .5f) continue;
        const float forte = n < -.9f ? .24f : 1.f;
        // As metades por baixo: entre duas faces não aparece fresta.
        pintar(p, CONTORNO_E, x, y, h, n, com_luz(cor, .7f * forte));
        pintar(p, CONTORNO_D, x, y, h, n, com_luz(cor, 1.f * forte));
        if (simples) continue;
        for (const Face& f : FACES) pintar(p, f, x, y, h, n, com_luz(cor, forte < 1 ? f.luz * forte : f.luz));
    }
}

float forca_do_clarao(float t) {
    if (t < BRANCO_S - .45f || t > DESPERTAR_S) return 0;
    if (t < BRANCO_S) return 1 - (BRANCO_S - t) / .45f;
    const float k = 1 - (t - BRANCO_S) / (DESPERTAR_S - BRANCO_S);
    return k * k;
}

void clarao(uint16_t* q, int w, float forca) {
    const uint32_t a = uint32_t(forca <= 0 ? 0 : forca >= 1 ? 32 : forca * 32);
    if (!a) return;
    constexpr uint32_t M = 0x07E0F81Fu;
    for (int i = 0, n = w * w; i < n; i++) {
        const uint32_t c = trocar(q[i]), s = (c | c << 16) & M;
        const uint32_t r = ((s * (32 - a) + M * a) >> 5) & M;
        q[i] = trocar(uint16_t(r | r >> 16));
    }
}

void aro(uint16_t* q, int w, float fracao, Cor cor, float alfa) {
    const uint32_t a = uint32_t(alfa <= 0 ? 0 : alfa >= 1 ? 32 : alfa * 32);
    if (!a || fracao <= 0) return;
    constexpr uint32_t M = 0x07E0F81Fu;
    const uint32_t cc = uint32_t((cor.r >> 3) << 11 | (cor.g >> 2) << 5 | cor.b >> 3), tinta = (cc | cc << 16) & M;
    const float m = float(w - 1) / 2, k = float(w) / 412, fora = 203 * k, dentro = 197 * k;
    const float fim = 6.2831853f * (fracao > 1 ? 1 : fracao), fx = std::sin(fim), fy = -std::cos(fim);
    for (int y = 0; y < w; y++) {
        const float dy = float(y) - m, f2 = fora * fora - dy * dy, d2 = dentro * dentro - dy * dy;
        if (f2 <= 0) continue;
        const int xf = int(std::sqrt(f2)), xd = d2 > 0 ? int(std::sqrt(d2)) : 0;
        for (int lado = -1; lado <= 1; lado += 2)
            for (int d = xd; d <= xf; d++) {
                const float dx = float(lado) * (float(d) + .5f);
                // Antes do fim do arco? Compara pelo lado da reta, sem calcular ângulo.
                const float cruz = dx * fy - dy * fx;
                const bool direita = dx > 0;
                const bool dentro_do_arco = fracao >= 1 || (fim <= 3.14159265f ? direita && cruz > 0 : direita || cruz > 0);
                if (!dentro_do_arco) continue;
                const int x = int(m + dx + .5f);
                if (x < 0 || x >= w) continue;
                uint16_t& v = q[y * w + x];
                const uint32_t c = trocar(v), s = (c | c << 16) & M;
                const uint32_t r = ((s * (32 - a) + tinta * a) >> 5) & M;
                v = trocar(uint16_t(r | r >> 16));
            }
    }
}

}  // namespace telas
