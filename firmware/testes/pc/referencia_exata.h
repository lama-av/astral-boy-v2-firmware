// Desenhador de referência, só para o teste no PC: lento, mas sem atalhos.
// Divide cada pixel em S x S pontinhos e conta quantos ficam dentro da forma (regra nonzero),
// dentro do traço (distância até a linha) e dentro de todos os recortes ao mesmo tempo.
// Serve de "régua" para conferir o desenhador da placa, que calcula a cobertura por fórmula.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

#include "desenho.h"

namespace referencia {

constexpr int S = 24;  // pontinhos por lado de cada pixel

struct Amostras {
    int w, h;  // em pontinhos
    std::vector<uint8_t> dentro;
    Amostras(int largura_px, int altura_px) : w(largura_px * S), h(altura_px * S), dentro(size_t(w) * h) {}
    void zerar() { std::fill(dentro.begin(), dentro.end(), uint8_t(0)); }
};

struct Px {
    float x, y;
};
using Poligono = std::vector<Px>;

inline std::vector<Poligono> em_pixels(const desenho::Contorno* c, int n, float escala) {
    std::vector<Poligono> r;
    for (int i = 0; i < n; i++) {
        Poligono p;
        for (int k = 0; k < c[i].n; k++) p.push_back({c[i].pontos[k].x * escala, c[i].pontos[k].y * escala});
        r.push_back(p);
    }
    return r;
}

// Preenche (nonzero) linha de pontinhos por linha de pontinhos.
inline void preencher(Amostras& a, const std::vector<Poligono>& forma) {
    struct Cruza { float x; int sentido; };
    std::vector<Cruza> cruzas;
    for (int sy = 0; sy < a.h; sy++) {
        const float y = (sy + 0.5f) / S;
        cruzas.clear();
        for (const Poligono& p : forma) {
            for (size_t i = 0; i < p.size(); i++) {
                const Px& u = p[i];
                const Px& v = p[(i + 1) % p.size()];
                if ((u.y <= y) == (v.y <= y)) continue;
                cruzas.push_back({u.x + (y - u.y) * (v.x - u.x) / (v.y - u.y), v.y > u.y ? 1 : -1});
            }
        }
        if (cruzas.empty()) continue;
        std::sort(cruzas.begin(), cruzas.end(), [](const Cruza& p, const Cruza& q) { return p.x < q.x; });
        int giro = 0;
        size_t k = 0;
        uint8_t* lin = a.dentro.data() + size_t(sy) * a.w;
        for (int sx = 0; sx < a.w; sx++) {
            const float x = (sx + 0.5f) / S;
            while (k < cruzas.size() && cruzas[k].x < x) giro += cruzas[k++].sentido;
            if (giro != 0) lin[sx] = 1;
        }
    }
}

// Traço: pontinho dentro se estiver a até meia largura de algum segmento.
// Pontas retas cortam no fim do traço; cantos e pontas redondas são círculos.
inline void tracar(Amostras& a, const std::vector<Poligono>& contornos, const desenho::Contorno* orig,
                   float meia, bool ponta_redonda) {
    for (size_t c = 0; c < contornos.size(); c++) {
        const Poligono& p = contornos[c];
        const bool fechado = orig[c].fechado;
        if (p.size() < 2) continue;
        const size_t segmentos = fechado ? p.size() : p.size() - 1;
        for (size_t i = 0; i < segmentos; i++) {
            const Px u = p[i], v = p[(i + 1) % p.size()];
            const float dx = v.x - u.x, dy = v.y - u.y, comp2 = dx * dx + dy * dy;
            const bool reta_u = !fechado && !ponta_redonda && i == 0;
            const bool reta_v = !fechado && !ponta_redonda && i == segmentos - 1;
            const int x0 = std::max(0, int(std::floor((std::min(u.x, v.x) - meia) * S)));
            const int x1 = std::min(a.w, int(std::ceil((std::max(u.x, v.x) + meia) * S)) + 1);
            const int y0 = std::max(0, int(std::floor((std::min(u.y, v.y) - meia) * S)));
            const int y1 = std::min(a.h, int(std::ceil((std::max(u.y, v.y) + meia) * S)) + 1);
            for (int sy = y0; sy < y1; sy++) {
                const float y = (sy + 0.5f) / S;
                for (int sx = x0; sx < x1; sx++) {
                    const float x = (sx + 0.5f) / S;
                    float t = comp2 > 0.f ? ((x - u.x) * dx + (y - u.y) * dy) / comp2 : 0.f;
                    if ((t < 0.f && reta_u) || (t > 1.f && reta_v)) continue;
                    t = t < 0.f ? 0.f : (t > 1.f ? 1.f : t);
                    const float ex = x - (u.x + t * dx), ey = y - (u.y + t * dy);
                    if (ex * ex + ey * ey <= meia * meia) a.dentro[size_t(sy) * a.w + sx] = 1;
                }
            }
        }
    }
}

inline void misturar_px(uint8_t* d, desenho::Cor c, float a) {
    const int a255 = int(a * 255.f + 0.5f);
    if (a255 <= 0) return;
    const uint8_t s[3] = {c.r, c.g, c.b};
    for (int k = 0; k < 3; k++) d[k] = uint8_t((s[k] * a255 + d[k] * (255 - a255) + 127) / 255);
}

// Desenha a lista inteira, mais os cantos pretos da tela redonda, em `rgb` (tam x tam x 3).
inline void desenhar(uint8_t* rgb, int tam, const desenho::Lista& lista, float escala) {
    Amostras forma(tam, tam), rec(tam, tam);
    for (int i = 0; i < tam * tam * 3; i++) rgb[i] = 0;
    for (int f = 0; f < lista.n_formas; f++) {
        const desenho::Forma& fm = lista.formas[f];
        const desenho::Caminho& cam = lista.caminhos[fm.caminho];
        const desenho::Contorno* cont = lista.contornos + cam.contorno;
        forma.zerar();
        if (fm.tipo == desenho::Tipo::Traco) {
            tracar(forma, em_pixels(cont, cam.n, escala), cont, 0.5f * fm.largura * escala, fm.ponta_redonda);
        } else {
            preencher(forma, em_pixels(cont, cam.n, escala));
        }
        for (int r = 0; r < fm.n_recortes; r++) {
            const desenho::Caminho& rc = lista.caminhos[fm.recortes[r]];
            rec.zerar();
            preencher(rec, em_pixels(lista.contornos + rc.contorno, rc.n, escala));
            for (size_t i = 0; i < forma.dentro.size(); i++) forma.dentro[i] &= rec.dentro[i];
        }
        for (int y = 0; y < tam; y++) {
            for (int x = 0; x < tam; x++) {
                int n = 0;
                for (int sy = 0; sy < S; sy++) {
                    const uint8_t* lin = forma.dentro.data() + size_t(y * S + sy) * forma.w + x * S;
                    for (int sx = 0; sx < S; sx++) n += lin[sx];
                }
                if (n) misturar_px(rgb + (size_t(y) * tam + x) * 3, fm.cor, fm.alfa * n / float(S * S));
            }
        }
    }
    // Cantos pretos: o que fica fora do círculo do tamanho da tela.
    const float c = 0.5f * tam, r2 = c * c;
    for (int y = 0; y < tam; y++) {
        for (int x = 0; x < tam; x++) {
            int fora = 0;
            for (int sy = 0; sy < S; sy++) {
                for (int sx = 0; sx < S; sx++) {
                    const float dx = x + (sx + 0.5f) / S - c, dy = y + (sy + 0.5f) / S - c;
                    fora += dx * dx + dy * dy > r2;
                }
            }
            if (fora) misturar_px(rgb + (size_t(y) * tam + x) * 3, {0, 0, 0}, fora / float(S * S));
        }
    }
}

}  // namespace referencia
