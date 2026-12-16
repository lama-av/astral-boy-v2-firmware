#include "festa.h"

#include <cmath>

namespace telas {

namespace {
constexpr float PI = 3.14159265f;

constexpr uint16_t cor(int r, int g, int b) {
    const int c = (r >> 3) << 11 | (g >> 2) << 5 | b >> 3;
    return uint16_t(c >> 8 | (c & 255) << 8);
}
constexpr uint16_t CORES[4] = {cor(255, 205, 60), cor(255, 110, 170), cor(90, 215, 255), cor(255, 150, 60)};

// Uma estrela de 4 pontas (`redonda`: um ponto).
void estrela(uint16_t* q, int w, float x, float y, float r, uint16_t c, bool redonda = false) {
    const int x0 = int(x - r), x1 = int(x + r) + 1, y0 = int(y - r), y1 = int(y + r) + 1;
    for (int j = y0 < 0 ? 0 : y0; j <= y1 && j < w; j++)
        for (int i = x0 < 0 ? 0 : x0; i <= x1 && i < w; i++) {
            const float dx = std::fabs(float(i) - x), dy = std::fabs(float(j) - y);
                // raiz(dx) + raiz(dy) < raiz(r), sem raiz: a curva de uma estrela
            const float s = r - dx - dy;
            if (redonda ? dx * dx + dy * dy < r * r : s > 0 && 4 * dx * dy < s * s) q[j * w + i] = c;
        }
}
}  // namespace

bool Festas::fazer(uint32_t dna, int marco) {
    if (marco <= 0) return false;
    for (auto& f : feitas)
        if (f.marco && f.dna == dna) {
            if (int(f.marco) >= marco) return false;
            f.marco = uint32_t(marco);
            return true;
        }
    feitas[prox % N] = {dna, uint32_t(marco)};
    prox = (prox + 1) % N;
    return true;
}

void festa(uint16_t* q, int w, float t, int marco) {
    if (t < 0 || t >= float(FESTA_S)) return;
    const float m = float(w - 1) / 2, k = float(w) / 412;
    if (marco >= 100) {  // a borda se acende dos dois lados, de baixo para cima, e some no fim
        const float cheio = std::fmin(1.f, t / 2), resta = std::fmin(1.f, (float(FESTA_S) - t) / 1.2f);
        const float meia = 6 * k * resta, fora = 196 * k + meia, dentro = 196 * k - meia;
        const float corte = m + 203 * k * (1 - 2 * cheio);  // acima desta linha ainda está apagada
        for (int y = corte > 0 ? int(corte) : 0; y < w; y++) {
            const float dy = float(y) - m, f2 = fora * fora - dy * dy, d2 = dentro * dentro - dy * dy;
            if (f2 <= 0) continue;
            const int xf = int(std::sqrt(f2)), xd = d2 > 0 ? int(std::sqrt(d2)) : 0, c = int(m);
            for (int d = xd; d <= xf; d++) {
                if (c - d >= 0) q[y * w + c - d] = CORES[0];
                if (c + 1 + d < w) q[y * w + c + 1 + d] = CORES[0];
            }
        }
    }
    const int n = marco >= 100 ? 64 : marco >= 30 ? 44 : 28;
    constexpr float VIDA = 1.5f;
    for (int i = 0; i < n; i++) {
        const float u = (t - (float(FESTA_S) - VIDA) * float(i) / float(n)) / VIDA;  // 0 a 1
        if (u <= 0 || u >= 1) continue;
        const float a = float(i) * 2.39996f;  // ângulo de ouro: espalha sem repetir
        const float r = (110 + 75 * std::sqrt(u)) * k;
        estrela(q, w, m + r * std::cos(a), m + r * std::sin(a), (22 + 6 * float(i % 4)) * std::sin(PI * u) * k,
                CORES[i % 4]);
    }
}

}  // namespace telas
