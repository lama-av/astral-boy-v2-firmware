// Desenhador da Nebulosa: ver desenho.h.
//
// Cobertura analítica por acumulação de área (a técnica do font-rs, de Raph Levien):
// cada aresta soma, nos pixels por onde passa, quanto da área do pixel fica à sua direita,
// com sinal pelo sentido da aresta. Somando a linha da esquerda para a direita, cada pixel
// fica com a fração exata coberta pela forma. |soma| limitada a 1 equivale à regra nonzero.
#include "desenho.h"

#include <cmath>
#include <cstring>

namespace desenho {

namespace {

constexpr float ERRO_CURVA_PX = 0.05f;  // erro máximo ao trocar um círculo por polígono

inline int piso(float v) { return static_cast<int>(std::floor(v)); }
inline int teto(float v) { return static_cast<int>(std::ceil(v)); }
inline int minimo(int a, int b) { return a < b ? a : b; }
inline int maximo(int a, int b) { return a > b ? a : b; }

int lados_do_circulo(float r) {
    if (r <= ERRO_CURVA_PX) return 8;
    float passo = 2.f * std::acos(1.f - ERRO_CURVA_PX / r);
    int n = teto(6.2831853f / passo);
    return n < 8 ? 8 : (n > 256 ? 256 : n);
}

// 8 bits, como o navegador: o arredondamento fica parecido com o do canvas.
inline uint8_t misturar(uint8_t fundo, uint8_t frente, int a255) {
    // (v + 1 + (v >> 8)) >> 8 é igual a v / 255 para todo v que aparece aqui (conferido para
    // todas as 256 x 256 x 256 combinações) e é bem mais rápido que dividir.
    const unsigned v = unsigned(frente * a255 + fundo * (255 - a255) + 127);
    return static_cast<uint8_t>((v + 1 + (v >> 8)) >> 8);
}

}  // namespace

size_t Quadro::bytes_necessarios(int largura, int altura) {
    return size_t(largura) * altura * 3                      // cores
           + size_t(largura + 2) * altura * sizeof(float)    // rascunho
           + size_t(largura) * altura;                       // máscara
}

Quadro::Quadro(int largura, int altura, void* memoria) : w_(largura), h_(altura) {
    auto* m = static_cast<uint8_t*>(memoria);
    acc_ = reinterpret_cast<float*>(m);  // primeiro, para ficar alinhado
    m += size_t(w_ + 2) * h_ * sizeof(float);
    rgb_ = m;
    m += size_t(w_) * h_ * 3;
    mascara_ = m;
    // O rascunho começa zerado e cada forma o devolve zerado ao ler (pintar, recortar): assim
    // não precisa apagar a região inteira antes de cada forma.
    std::memset(acc_, 0, size_t(w_ + 2) * h_ * sizeof(float));
}

void Quadro::limpar(Cor cor) {
    if (w_ <= 0 || h_ <= 0) return;
    // a primeira linha pixel a pixel; as outras são cópias dela (bem mais rápido)
    uint8_t* p = rgb_;
    for (int x = 0; x < w_; x++, p += 3) {
        p[0] = cor.r;
        p[1] = cor.g;
        p[2] = cor.b;
    }
    const size_t linha = size_t(w_) * 3;
    for (int y = 1; y < h_; y++) std::memcpy(rgb_ + y * linha, rgb_, linha);
}

Quadro::Regiao Quadro::limitar(Regiao r) const {
    r.x0 = maximo(r.x0, 0);
    r.y0 = maximo(r.y0, 0);
    r.x1 = minimo(r.x1, w_);
    r.y1 = minimo(r.y1, h_);
    if (recorte_ativo_) {
        r.x0 = maximo(r.x0, rec_.x0);
        r.y0 = maximo(r.y0, rec_.y0);
        r.x1 = minimo(r.x1, rec_.x1);
        r.y1 = minimo(r.y1, rec_.y1);
    }
    return r;
}

Quadro::Regiao Quadro::regiao_dos(const Contorno* contornos, int n, float folga) const {
    float x0 = 1e30f, y0 = 1e30f, x1 = -1e30f, y1 = -1e30f;
    for (int c = 0; c < n; c++) {
        for (int i = 0; i < contornos[c].n; i++) {
            const Ponto& p = contornos[c].pontos[i];
            x0 = p.x < x0 ? p.x : x0;
            y0 = p.y < y0 ? p.y : y0;
            x1 = p.x > x1 ? p.x : x1;
            y1 = p.y > y1 ? p.y : y1;
        }
    }
    if (x1 < x0) return {0, 0, 0, 0};
    return limitar({piso(x0 * escala_ - folga) - 1, piso(y0 * escala_ - oy_ - folga) - 1,
                    teto(x1 * escala_ + folga) + 1, teto(y1 * escala_ - oy_ + folga) + 1});
}

void Quadro::comecar(Regiao r) {
    reg_ = r;  // o rascunho já está zerado (ver o construtor)
}

// Aresta em pixels do quadro. O que sai pelos lados da região é empurrado para a borda
// (a área à direita continua certa); o que sai por cima ou por baixo é cortado em linha().
void Quadro::aresta(float ax, float ay, float bx, float by) {
    if (reg_.vazia() || ay == by) return;
    ax -= reg_.x0;
    bx -= reg_.x0;
    ay -= reg_.y0;
    by -= reg_.y0;
    const float W = float(reg_.x1 - reg_.x0);
    float t[4] = {0.f, 1.f, 1.f, 1.f};
    int nt = 1;
    if ((ax < 0.f) != (bx < 0.f)) t[nt++] = (0.f - ax) / (bx - ax);
    if ((ax < W) != (bx < W)) t[nt++] = (W - ax) / (bx - ax);
    if (nt == 3 && t[2] < t[1]) {
        float tmp = t[1];
        t[1] = t[2];
        t[2] = tmp;
    }
    t[nt++] = 1.f;
    for (int i = 0; i + 1 < nt; i++) {
        if (t[i + 1] <= t[i]) continue;
        float px0 = ax + (bx - ax) * t[i], py0 = ay + (by - ay) * t[i];
        float px1 = ax + (bx - ax) * t[i + 1], py1 = ay + (by - ay) * t[i + 1];
        px0 = px0 < 0.f ? 0.f : (px0 > W ? W : px0);
        px1 = px1 < 0.f ? 0.f : (px1 > W ? W : px1);
        linha(px0, py0, px1, py1);
    }
}

void Quadro::linha(float x0, float y0, float x1, float y1) {
    if (y0 == y1) return;
    float dir = 1.f;
    if (y0 > y1) {
        dir = -1.f;
        float tx = x0, ty = y0;
        x0 = x1;
        y0 = y1;
        x1 = tx;
        y1 = ty;
    }
    const int H = reg_.y1 - reg_.y0;
    const int passo_linha = reg_.x1 - reg_.x0 + 2;
    const float dxdy = (x1 - x0) / (y1 - y0);
    float x = x0;
    if (y0 < 0.f) x -= y0 * dxdy;
    const int ya = maximo(0, piso(y0));
    const int yb = minimo(H, teto(y1));
    for (int y = ya; y < yb; y++) {
        float* lin = acc_ + size_t(y) * passo_linha;
        float topo = float(y) > y0 ? float(y) : y0;
        float base = float(y + 1) < y1 ? float(y + 1) : y1;
        float dy = base - topo;
        if (dy <= 0.f) continue;
        float xprox = x + dxdy * dy;
        float d = dy * dir;
        float xa = x < xprox ? x : xprox;
        float xb = x < xprox ? xprox : x;
        float xa_piso = std::floor(xa);
        int xai = int(xa_piso);
        float xb_teto = std::ceil(xb);
        int xbi = int(xb_teto);
        if (xbi <= xai + 1) {
            float xmf = 0.5f * (x + xprox) - xa_piso;
            lin[xai] += d - d * xmf;
            lin[xai + 1] += d * xmf;
        } else {
            float s = 1.f / (xb - xa);
            float xaf = xa - xa_piso;
            float a0 = 0.5f * s * (1.f - xaf) * (1.f - xaf);
            float xbf = xb - xb_teto + 1.f;
            float am = 0.5f * s * xbf * xbf;
            lin[xai] += d * a0;
            if (xbi == xai + 2) {
                lin[xai + 1] += d * (1.f - a0 - am);
            } else {
                float a1 = s * (1.5f - xaf);
                lin[xai + 1] += d * (a1 - a0);
                for (int xi = xai + 2; xi < xbi - 1; xi++) lin[xi] += d * s;
                float a2 = a1 + float(xbi - xai - 3) * s;
                lin[xbi - 1] += d * (1.f - a2 - am);
            }
            lin[xbi] += d * am;
        }
        x = xprox;
    }
}

// Polígono em pixels, sempre somado no sentido positivo: assim as peças de um traço
// (retângulos e círculos) se juntam em vez de se cancelarem.
void Quadro::poligono_px(const Ponto* p, int n) {
    float area = 0.f;
    for (int i = 0; i < n; i++) {
        const Ponto& a = p[i];
        const Ponto& b = p[(i + 1) % n];
        area += a.x * b.y - b.x * a.y;
    }
    if (area >= 0.f) {
        for (int i = 0; i < n; i++) aresta(p[i].x, p[i].y, p[(i + 1) % n].x, p[(i + 1) % n].y);
    } else {
        for (int i = n - 1; i >= 0; i--) aresta(p[(i + 1) % n].x, p[(i + 1) % n].y, p[i].x, p[i].y);
    }
}

void Quadro::pintar(Cor cor, float alfa, bool acumulada) {
    if (reg_.vazia()) return;
    const int W = reg_.x1 - reg_.x0, H = reg_.y1 - reg_.y0;
    const int passo_linha = W + 2;
    if (alfa <= 0.f) {  // nada a pintar, mas o rascunho volta zerado
        std::memset(acc_, 0, size_t(passo_linha) * H * sizeof(float));
        return;
    }
    // Sem recorte, numa forma preenchida, onde o rascunho é zero a cobertura não muda: o trecho
    // inteiro leva a mesma cor, de uma vez.
    const bool trechos = acumulada && !recorte_ativo_;
    for (int y = 0; y < H; y++) {
        float* lin = acc_ + size_t(y) * passo_linha;
        const int py = reg_.y0 + y;
        uint8_t* const base = rgb_ + (size_t(py) * w_ + reg_.x0) * 3;
        const uint8_t* msk = mascara_ + size_t(py) * w_ + reg_.x0;
        float soma = 0.f;
        int a255 = 0;
        int x = 0;
        while (x < W) {
            const float v = lin[x];
            if (trechos && v == 0.f && x > 0) {
                int fim = x + 1;
                while (fim < W && lin[fim] == 0.f) fim++;
                if (a255 > 0) {
                    uint8_t* dst = base + 3 * x;
                    if (a255 >= 255) {
                        for (int i = x; i < fim; i++, dst += 3) dst[0] = cor.r, dst[1] = cor.g, dst[2] = cor.b;
                    } else {
                        for (int i = x; i < fim; i++, dst += 3) {
                            dst[0] = misturar(dst[0], cor.r, a255);
                            dst[1] = misturar(dst[1], cor.g, a255);
                            dst[2] = misturar(dst[2], cor.b, a255);
                        }
                    }
                }
                x = fim;
                continue;
            }
            lin[x] = 0.f;
            soma = acumulada ? soma + v : v;
            float c = std::fabs(soma);
            if (c > 1.f) c = 1.f;
            float a = c * alfa;
            if (recorte_ativo_) a *= msk[x] * (1.f / 255.f);
            a255 = int(a * 255.f + 0.5f);
            if (a255 > 0) {
                uint8_t* dst = base + 3 * x;
                if (a255 >= 255) {
                    dst[0] = cor.r;
                    dst[1] = cor.g;
                    dst[2] = cor.b;
                } else {
                    dst[0] = misturar(dst[0], cor.r, a255);
                    dst[1] = misturar(dst[1], cor.g, a255);
                    dst[2] = misturar(dst[2], cor.b, a255);
                }
            }
            x++;
        }
        lin[W] = lin[W + 1] = 0.f;
    }
}

void Quadro::preencher(const Contorno* contornos, int n, Cor cor, float alfa) {
    comecar(regiao_dos(contornos, n, 0.f));
    if (reg_.vazia()) return;
    const float s = escala_, oy = float(oy_);
    for (int c = 0; c < n; c++) {
        const Contorno& k = contornos[c];
        for (int i = 0; i < k.n; i++) {
            const Ponto& a = k.pontos[i];
            const Ponto& b = k.pontos[(i + 1) % k.n];
            aresta(a.x * s, a.y * s - oy, b.x * s, b.y * s - oy);
        }
    }
    pintar(cor, alfa, true);
}

namespace {

// Quanto de um pixel (largura 1, centro a `d` do meio do traço) cai dentro de uma faixa de
// meia-largura `meia`. É exato para traços retos alinhados e muito próximo nos outros casos,
// inclusive para traços mais finos que um pixel.
inline float cobertura_faixa(float d, float meia) {
    float a = d - 0.5f > -meia ? d - 0.5f : -meia;
    float b = d + 0.5f < meia ? d + 0.5f : meia;
    return b > a ? b - a : 0.f;
}

inline float limitar01(float v) { return v < 0.f ? 0.f : (v > 1.f ? 1.f : v); }

}  // namespace

// Traço: cada segmento vira uma "cápsula" (cantos e pontas redondos de graça), e cada pixel
// fica com a maior cobertura entre os segmentos. Pontas retas cortam a cápsula no fim.
void Quadro::tracar(const Contorno* contornos, int n, float largura, bool ponta_redonda, Cor cor,
                    float alfa) {
    const float s = escala_, oy = float(oy_);
    const float meia = 0.5f * largura * s;
    if (meia <= 0.f) return;
    comecar(regiao_dos(contornos, n, meia));
    if (reg_.vazia()) return;
    const int passo_linha = reg_.x1 - reg_.x0 + 2;
    for (int c = 0; c < n; c++) {
        const Contorno& k = contornos[c];
        if (k.n < 2) continue;
        const int segmentos = k.fechado ? k.n : k.n - 1;
        for (int i = 0; i < segmentos; i++) {
            const Ponto& pa = k.pontos[i];
            const Ponto& pb = k.pontos[(i + 1) % k.n];
            const float ax = pa.x * s, ay = pa.y * s - oy, bx = pb.x * s, by = pb.y * s - oy;
            const float dx = bx - ax, dy = by - ay;
            const float comp2 = dx * dx + dy * dy;
            const float comp = std::sqrt(comp2);
            // Ponta reta só no começo do primeiro e no fim do último segmento de um traço aberto.
            const bool reta_a = !k.fechado && !ponta_redonda && i == 0;
            const bool reta_b = !k.fechado && !ponta_redonda && i == segmentos - 1;
            if (comp < 1e-6f && (reta_a || reta_b)) continue;
            const int x0 = maximo(reg_.x0, piso((ax < bx ? ax : bx) - meia) - 1);
            const int x1 = minimo(reg_.x1, teto((ax > bx ? ax : bx) + meia) + 1);
            const int y0 = maximo(reg_.y0, piso((ay < by ? ay : by) - meia) - 1);
            const int y1 = minimo(reg_.y1, teto((ay > by ? ay : by) + meia) + 1);
            const float ux = comp > 1e-6f ? dx / comp : 1.f, uy = comp > 1e-6f ? dy / comp : 0.f;
            for (int y = y0; y < y1; y++) {
                float* lin = acc_ + size_t(y - reg_.y0) * passo_linha - reg_.x0;
                const float py = y + 0.5f - ay;
                for (int x = x0; x < x1; x++) {
                    if (lin[x] >= 1.f) continue;  // já coberto por inteiro: nada a ganhar
                    const float px = x + 0.5f - ax;
                    const float ao_longo = px * ux + py * uy;      // distância andada desde a
                    const float lado = std::fabs(px * uy - py * ux);  // distância da reta
                    float d, ponta = 1.f;
                    if (ao_longo < 0.f) {
                        d = reta_a ? lado : std::sqrt(px * px + py * py);
                    } else if (ao_longo > comp) {
                        const float qx = x + 0.5f - bx, qy = y + 0.5f - by;
                        d = reta_b ? lado : std::sqrt(qx * qx + qy * qy);
                    } else {
                        d = lado;
                    }
                    if (reta_a) ponta *= limitar01(0.5f + ao_longo);
                    if (reta_b) ponta *= limitar01(0.5f + comp - ao_longo);
                    const float cob = cobertura_faixa(d, meia) * ponta;
                    if (cob > lin[x]) lin[x] = cob;
                }
            }
        }
    }
    pintar(cor, alfa, false);
}

void Quadro::recortar(const Contorno* contornos, int n) {
    Regiao r = regiao_dos(contornos, n, 0.f);
    comecar(r);
    const float s = escala_, oy = float(oy_);
    if (!r.vazia()) {
        for (int c = 0; c < n; c++) {
            const Contorno& k = contornos[c];
            for (int i = 0; i < k.n; i++) {
                const Ponto& a = k.pontos[i];
                const Ponto& b = k.pontos[(i + 1) % k.n];
                aresta(a.x * s, a.y * s - oy, b.x * s, b.y * s - oy);
            }
        }
        const int W = r.x1 - r.x0, H = r.y1 - r.y0, passo_linha = W + 2;
        for (int y = 0; y < H; y++) {
            const float* lin = acc_ + size_t(y) * passo_linha;
            uint8_t* msk = mascara_ + size_t(r.y0 + y) * w_ + r.x0;
            float* linz = const_cast<float*>(lin);
            float soma = 0.f;
            for (int x = 0; x < W; x++) {
                soma += lin[x];
                linz[x] = 0.f;  // o rascunho volta zerado
                float c = std::fabs(soma);
                if (c > 1.f) c = 1.f;
                if (recorte_ativo_) c *= msk[x] * (1.f / 255.f);
                msk[x] = uint8_t(c * 255.f + 0.5f);
            }
            linz[W] = linz[W + 1] = 0.f;
        }
    }
    rec_ = r;  // fora daqui, o recorte esconde tudo
    recorte_ativo_ = true;
}

void Quadro::sem_recorte() { recorte_ativo_ = false; }

void Quadro::cantos_redondos() {
    const bool tinha_recorte = recorte_ativo_;
    recorte_ativo_ = false;
    comecar({0, 0, w_, h_});
    const float W = float(w_), H = float(h_);
    // O quadro inteiro num sentido e o círculo no outro: sobra só o lado de fora do círculo.
    Ponto q[4] = {{0.f, 0.f}, {W, 0.f}, {W, H}, {0.f, H}};
    poligono_px(q, 4);
    const float altura_tela = altura_tela_ > 0 ? float(altura_tela_) : H;
    const float cx = 0.5f * W, cy = 0.5f * altura_tela - float(oy_), r = 0.5f * W;
    const int n = lados_do_circulo(r);
    float px = cx + r, py = cy;
    for (int i = 1; i <= n; i++) {
        float a = -6.2831853f * i / n;
        float qx = cx + r * std::cos(a), qy = cy + r * std::sin(a);
        aresta(px, py, qx, qy);
        px = qx;
        py = qy;
    }
    pintar({0, 0, 0}, 1.f, true);
    recorte_ativo_ = tinha_recorte;
}

Cantos::Cantos(int largura, int altura_tela) : w_(largura), h_(altura_tela) {
    std::vector<uint8_t> mem(Quadro::bytes_necessarios(largura, 1));
    esq_.resize(h_);
    dir_.resize(h_);
    inicio_.resize(h_);
    for (int y = 0; y < h_; y++) {
        Quadro q(w_, 1, mem.data());
        q.definir_faixa(y, h_);
        q.limpar({255, 255, 255});
        q.cantos_redondos();
        const uint8_t* p = q.rgb();
        int e = 0, d = w_;
        while (e < w_ && p[3 * e] != 255) e++;
        if (e < w_)
            while (d > e && p[3 * (d - 1)] != 255) d--;
        else
            d = w_;
        esq_[y] = uint16_t(e);
        dir_[y] = uint16_t(d);
        inicio_[y] = uint32_t(alfa_.size());
        for (int x = 0; x < e; x++) alfa_.push_back(uint8_t(255 - p[3 * x]));
        for (int x = d; x < w_; x++) alfa_.push_back(uint8_t(255 - p[3 * x]));
    }
}

void Quadro::cantos_redondos(const Cantos& c) {
    for (int y = 0; y < h_; y++) {
        const int ty = oy_ + y;
        if (ty < 0 || ty >= c.h_) continue;
        const uint8_t* a = c.alfa_.data() + c.inicio_[ty];
        uint8_t* lin = rgb_ + size_t(y) * w_ * 3;
        auto escurecer = [&](int x0, int x1) {
            for (int x = x0; x < x1 && x < w_; x++, a++) {
                const int k = *a;
                if (k == 0) continue;
                uint8_t* p = lin + 3 * x;
                if (k == 255) {
                    p[0] = p[1] = p[2] = 0;
                } else {
                    p[0] = misturar(p[0], 0, k);
                    p[1] = misturar(p[1], 0, k);
                    p[2] = misturar(p[2], 0, k);
                }
            }
        };
        escurecer(0, c.esq_[ty]);
        escurecer(c.dir_[ty], c.w_);
    }
}

namespace {
inline uint32_t em_565(const uint8_t* p) {
    const uint32_t v = uint32_t((p[0] >> 3) << 11 | (p[1] >> 2) << 5 | (p[2] >> 3));
    return ((v >> 8) | (v << 8)) & 0xFFFF;  // bytes trocados
}
}  // namespace

void Quadro::para_rgb565(uint16_t* destino) const {
    const int n = w_ * h_;
    const uint8_t* p = rgb_;
    int i = 0;
    // dois pixels por escrita de 32 bits quando o destino está alinhado (a PSRAM agradece)
    if ((reinterpret_cast<uintptr_t>(destino) & 3) == 0) {
        uint32_t* d = reinterpret_cast<uint32_t*>(destino);
        for (; i + 1 < n; i += 2, p += 6) *d++ = em_565(p) | (em_565(p + 3) << 16);
    }
    for (; i < n; i++, p += 3) destino[i] = uint16_t(em_565(p));
}

void desenhar_lista(Quadro& q, const Lista& lista) {
    int n_atual = 0;
    int16_t atual[2] = {-1, -1};
    for (int f = 0; f < lista.n_formas; f++) {
        const Forma& forma = lista.formas[f];
        bool mudou = forma.n_recortes != n_atual;
        for (int i = 0; !mudou && i < n_atual; i++) mudou = forma.recortes[i] != atual[i];
        if (mudou) {
            q.sem_recorte();
            for (int i = 0; i < forma.n_recortes; i++) {
                const Caminho& r = lista.caminhos[forma.recortes[i]];
                q.recortar(lista.contornos + r.contorno, r.n);
                atual[i] = forma.recortes[i];
            }
            n_atual = forma.n_recortes;
        }
        const Caminho& cam = lista.caminhos[forma.caminho];
        if (forma.tipo == Tipo::Traco) {
            q.tracar(lista.contornos + cam.contorno, cam.n, forma.largura, forma.ponta_redonda, forma.cor,
                     forma.alfa);
        } else {
            q.preencher(lista.contornos + cam.contorno, cam.n, forma.cor, forma.alfa);
        }
    }
    q.sem_recorte();
}

}  // namespace desenho
