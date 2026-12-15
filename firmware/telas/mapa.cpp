#include "mapa.h"

#include <cmath>
#include <cstdlib>

namespace telas {

namespace {
constexpr Celula PASSO[6] = {{1, 0}, {1, -1}, {0, -1}, {-1, 0}, {-1, 1}, {0, 1}};
}

Celula vizinha(Celula c, int d) { return {c.q + PASSO[d].q, c.r + PASSO[d].r}; }

int direcao(float dx, float dy) {
    const int d = int(std::lround(std::atan2(-dy, dx) / (3.14159265f / 3)));
    return (d + 6) % 6;
}

int distancia(Celula a, Celula b) {
    const int q = a.q - b.q, r = a.r - b.r;
    return (std::abs(q) + std::abs(r) + std::abs(q + r)) / 2;
}

Celula celula(int i) {
    if (i <= 0) return {};
    int k = 1;
    for (i--; i >= 6 * k; k++) i -= 6 * k;
    Celula c{k, 0};
    for (int lado = 0; i > 0; lado++)
        for (int p = 0; p < k && i > 0; p++, i--) c = vizinha(c, (lado + 2) % 6);
    return c;
}

int indice_da(Celula alvo) {
    const int k = distancia(alvo, {});
    if (k == 0) return 0;
    int i = 1 + 3 * k * (k - 1);
    Celula c{k, 0};
    for (int lado = 0; lado < 6; lado++)
        for (int p = 0; p < k; p++, i++) {
            if (c.q == alvo.q && c.r == alvo.r) return i;
            c = vizinha(c, (lado + 2) % 6);
        }
    return -1;
}

}  // namespace telas
