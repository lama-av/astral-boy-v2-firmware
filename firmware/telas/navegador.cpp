#include "navegador.h"

#include <cmath>
#include <cstddef>
#include <cstring>

namespace telas {

namespace {
constexpr float C = 206.f, LADO = 412.f;
constexpr float ANDAR_MIN = 14.f;                    // menos que isto ainda é um toque parado
constexpr float METADE = .25f, RAPIDO = .8f;         // passou de 1/4 da tela, ou foi rápido: troca
constexpr double SEM_DEDO = .07;                     // o touch às vezes falha uma leitura
constexpr float APONTAR = 30.f;                      // no mapa: anda isto antes de escolher o vizinho
constexpr double TOQUE_MAX = .6;                     // mais que isto é segurar, não tocar
constexpr double DECIDIR_CARINHO = .35;              // dedo parado na borda do rosto: é carinho
}  // namespace

const char* nome(Tela t) {
    static const char* const N[] = {"rosto", "constelacao", "jornada", "cristais", "eu", "relogio"};
    return t < Tela::N ? N[int(t)] : "?";
}

// ---- Navegador ----

float Navegador::avanco(double agora) const {
    if (!em_troca()) return 0;
    if (dedo_) return de_;
    float k = dura_ > 0 ? float((agora - inicio_) / dura_) : 1.f;
    if (k > 1) k = 1;
    if (k < 0) k = 0;
    k = 1 - (1 - k) * (1 - k) * (1 - k);  // chega freando
    return de_ + (ate_ - de_) * k;
}

bool Navegador::comecar(Dir d, const Contexto& c, double agora) {
    mexeu(agora);
    if (em_troca() || d == Dir::Nenhuma) return false;
    Lugar p = atual_;
    if (atual_.tela == Tela::Relogio) {
        if (d != Dir::Cima) return false;
        p = Lugar();
    } else if (d == Dir::Esquerda || d == Dir::Direita) {
        const int n = NO_CARROSSEL;
        p = Lugar();  // toda tela abre no começo
        p.tela = Tela((int(atual_.tela) + (d == Dir::Esquerda ? 1 : n - 1)) % n);
        if (p.tela == Tela::Constelacao) p.foco = c.foco;
        if (p.tela == Tela::Astrolabio) p.signo = c.signo;
    } else {
        const int passo = d == Dir::Cima ? 1 : -1;
        switch (atual_.tela) {
            case Tela::Rosto:
                if (d == Dir::Baixo) p.tela = Tela::Relogio;
                else p.rosto = c.proximo_rosto;
                break;
            case Tela::Constelacao:
                if (atual_.card < 0) return false;  // no mapa quem anda é a câmera
                if (d == Dir::Baixo) p.card = -1;
                break;
            case Tela::Astrolabio:
                if (atual_.signo == RODA) return false;  // ali quem anda é a roleta
                if (d == Dir::Baixo) p.signo = RODA, p.foco = atual_.signo;
                break;
            case Tela::Eu:
                if (atual_.parte + passo >= 0 && atual_.parte + passo < int(Parte::N)) p.parte += passo;
                break;
            case Tela::Cristais:
            case Tela::Relogio:
            case Tela::N: break;
        }
    }
    destino_ = p;
    tem_destino_ = !(p == atual_);
    dir_ = d;
    dedo_ = true;
    de_ = 0;
    return true;
}

void Navegador::arrastar(float f, double agora) {
    mexeu(agora);
    if (!em_troca() || !dedo_) return;
    if (f < 0) f = 0;
    if (!tem_destino_) f = .12f * (1 - std::exp(-2 * f));  // fim da linha: estica pouco
    de_ = f > 1 ? 1 : f;
}

void Navegador::soltar(float v, double agora) {
    mexeu(agora);
    if (!em_troca() || !dedo_) return;
    ate_ = tem_destino_ && v > -RAPIDO / 2 && (de_ > METADE || v > RAPIDO) ? 1.f : 0.f;
    dedo_ = false;
    inicio_ = agora;
    dura_ = .12 + .2 * std::fabs(ate_ - de_);
}

void Navegador::sozinho(const Lugar& para, Dir d, double agora) {
    destino_ = para;
    tem_destino_ = true;
    dir_ = d;
    dedo_ = false;
    de_ = 0, ate_ = 1;
    inicio_ = agora;
    dura_ = .32;
}

bool Navegador::passar(Dir d, const Contexto& c, double agora) {
    if (!comecar(d, c, agora)) return false;
    if (tem_destino_) {
        sozinho(destino_, d, agora);
    } else {
        de_ = .06f;  // dá só uma esticadinha
        soltar(0, agora);
    }
    return true;
}

void Navegador::mover(int d, int quantos, double agora) {
    mexeu(agora);
    if (em_troca() || atual_.tela != Tela::Constelacao || atual_.card >= 0) return;
    const int v = indice_da(vizinha(celula(atual_.foco), d));
    const bool tem = v >= 0 && v < quantos;
    cam_de_ = camera(agora);
    cam_puxa_ = tem ? -1 : d;
    if (tem) atual_.foco = v;
    cam_inicio_ = agora;
    cam_dura_ = .25;
}

Navegador::Camera Navegador::camera(double agora) const {
    const Celula c = celula(atual_.foco);
    const Camera alvo{float(c.q), float(c.r)};
    if (!camera_andando(agora)) return alvo;
    const float k = float((agora - cam_inicio_) / cam_dura_);
    if (cam_puxa_ >= 0) {
        const Celula p = vizinha({}, cam_puxa_);
        const float f = .15f * std::sin(3.14159265f * k);
        return {alvo.q + f * float(p.q), alvo.r + f * float(p.r)};
    }
    const float falta = (1 - k) * (1 - k) * (1 - k);  // chega freando
    return {alvo.q + (cam_de_.q - alvo.q) * falta, alvo.r + (cam_de_.r - alvo.r) * falta};
}

void Navegador::ir(Tela t, double agora, int foco) {
    mexeu(agora);
    if (em_troca() || t >= Tela::N || t == atual_.tela) return;
    Lugar p;
    p.tela = t;
    if (t == Tela::Constelacao) p.foco = foco;
    if (t == Tela::Astrolabio) p.signo = foco;
    if (t == Tela::Relogio || atual_.tela == Tela::Relogio) {
        sozinho(p, t == Tela::Relogio ? Dir::Baixo : Dir::Cima, agora);
        return;
    }
    const int n = NO_CARROSSEL;
    sozinho(p, (int(t) - int(atual_.tela) + n) % n <= n / 2 ? Dir::Esquerda : Dir::Direita, agora);
}

void Navegador::abrir_card(int vaga, double agora) {
    mexeu(agora);
    if (em_troca() || atual_.tela != Tela::Constelacao || vaga < 0) return;
    Lugar p = atual_;
    p.card = vaga;
    sozinho(p, Dir::Cima, agora);
}

void Navegador::fechar_card(double agora) {
    mexeu(agora);
    if (em_troca() || atual_.card < 0) return;
    Lugar p = atual_;
    p.card = -1;
    sozinho(p, Dir::Baixo, agora);
}

void Navegador::pular(const Lugar& l, double agora) {
    mexeu(agora);
    dir_ = Dir::Nenhuma;
    dedo_ = roda_dedo_ = false;
    cam_dura_ = roda_dura_ = 0;
    atual_ = l;
}

void Navegador::abrir_signo(int signo, double agora) {
    mexeu(agora);
    if (em_troca() || atual_.tela != Tela::Astrolabio || signo < 0 || signo > RODA || signo == atual_.signo) return;
    Lugar p = atual_;
    p.signo = signo;
    p.foco = signo == RODA ? atual_.signo : 0;
    sozinho(p, signo == RODA ? Dir::Baixo : Dir::Cima, agora);
}

float Navegador::roda(double agora) const {
    if (!roda_andando(agora)) return roda_ate_;
    const float falta = 1 - float((agora - roda_inicio_) / roda_dura_);
    return roda_ate_ + (roda_de_ - roda_ate_) * falta * falta * falta;  // chega freando
}

void Navegador::girar(float casas, double agora) {
    mexeu(agora);
    if (em_troca() || atual_.tela != Tela::Astrolabio || atual_.signo != RODA) return;
    roda_ate_ = roda(agora) - casas;  // a roda vai para a direita: chega ao topo quem estava à esquerda
    roda_dedo_ = true;
}

void Navegador::rolar(float ate, double agora) {
    roda_de_ = roda(agora);
    roda_ate_ = ate;
    roda_dedo_ = false;
    roda_inicio_ = agora;
    roda_dura_ = std::fmin(.9f, .2f + .12f * std::fabs(ate - roda_de_));
    atual_.foco = ((int(ate) % RODA) + RODA) % RODA;
}

void Navegador::largar(float v, double agora) {
    mexeu(agora);
    if (!roda_dedo_) return;
    const float embalo = std::fmax(-8.f, std::fmin(8.f, v * .3f));
    rolar(std::round(roda(agora) - embalo), agora);
}

void Navegador::girar_ate(int signo, double agora) {
    mexeu(agora);
    if (em_troca() || atual_.tela != Tela::Astrolabio || atual_.signo != RODA || signo < 0 || signo >= RODA) return;
    const float topo = std::round(roda(agora));
    int d = (signo - int(topo)) % RODA;
    if (d < 0) d += RODA;
    if (d > RODA / 2) d -= RODA;  // pelo lado mais curto
    rolar(topo + float(d), agora);
}

void Navegador::negar(double agora) {
    mexeu(agora);
    if (em_troca() || roda_dedo_) return;
    roda_de_ = roda_ate_ + .22f;
    roda_inicio_ = agora;
    roda_dura_ = .35;
}

Navegador::Fim Navegador::passo(double agora) {
    if (em_troca()) {
        if (dedo_ || agora - inicio_ < dura_) return Fim::Nada;
        dir_ = Dir::Nenhuma;
        if (ate_ < .5f) return Fim::Voltou;
        atual_ = destino_;
        atual_.rosto = -1;
        cam_dura_ = roda_dura_ = 0;
        roda_dedo_ = false;
        roda_ate_ = float(atual_.foco);
        if (atual_.tela == Tela::Relogio) mexeu(agora);  // os 3 s contam de quando ele chega
        return Fim::Chegou;
    }
    const double espera = atual_.tela == Tela::Relogio ? RELOGIO_SOME : VOLTA_AO_ROSTO;
    if (!presa_ && atual_.tela != Tela::Rosto && agora - ultimo_ >= espera) ir(Tela::Rosto, agora);
    return Fim::Nada;
}

// ---- Gestos ----

namespace {
// Quantas casas da roleta o dedo andou, de um ponto ao outro.
float casas(float x0, float y0, float x1, float y1) {
    const float ax = x0 - C, ay = y0 - C, bx = x1 - C, by = y1 - C;
    const float cruz = ax * by - ay * bx;
    constexpr float MEIO = 70;  // perto do centro, um nada de dedo daria meia volta
    const float a = std::hypot(ax, ay) > MEIO && std::hypot(bx, by) > MEIO ? std::atan2(cruz, ax * bx + ay * by)
                                                                           : cruz / (MEIO * MEIO);
    return a * 6 / 3.14159265f;
}
}  // namespace

Gestos::Saida Gestos::passo(bool encostou, float x, float y, double agora, Modo modo, bool ocupado) {
    const bool no_rosto = modo == Modo::Rosto;
    Saida s;
    if (encostou) {
        visto_ = agora;
        x_ = x, y_ = y;
    } else if (fase_ != Fase::Solto && agora - visto_ < SEM_DEDO) {
        encostou = true;  // pode ser só uma leitura que falhou: espera um pouco
    }
    if (!encostou) {
        if (fase_ == Fase::Arraste || fase_ == Fase::Gira) {
            s.tipo = fase_ == Fase::Gira ? Tipo::Largou : Tipo::Soltou;
            s.valor = vel_;
        } else if (fase_ == Fase::Espera) {
            if (modo == Modo::Mapa && std::hypot(x_ - x0_, y_ - y0_) >= ANDAR_MIN) {
                s.tipo = Tipo::Apontou;
                s.vizinho = direcao(x0_ - x_, y0_ - y_);
            } else if (visto_ - t0_ < TOQUE_MAX) {
                s.tipo = Tipo::Tocou;
                s.x = x_, s.y = y_;
            }
        }
        fase_ = Fase::Solto;
        return s;
    }
    if (fase_ == Fase::Solto) {
        x0_ = x, y0_ = y, t0_ = agora;
        const bool no_meio = std::hypot(x - C, y - C) < C - FAIXA_BORDA_PX;
        fase_ = ocupado ? Fase::Ignora : no_rosto && no_meio ? Fase::Carinho : Fase::Espera;
    }
    const float dx = x_ - x0_, dy = y_ - y0_;
    if (fase_ == Fase::Espera) {
        if (std::hypot(dx, dy) >= ANDAR_MIN) {
            // no rosto, precisa vir da borda para dentro; andar pela beirada é carinho
            if (no_rosto && dx * (C - x0_) + dy * (C - y0_) <= 0) {
                fase_ = Fase::Carinho;
            } else if ((modo == Modo::Mapa || modo == Modo::Roda) && !(std::hypot(x0_ - C, y0_ - C) >= C - FAIXA_BORDA_PX &&
                                               std::fabs(x0_ - C) > std::fabs(y0_ - C) &&
                                               std::fabs(dx) > std::fabs(dy) && dx * (C - x0_) > 0)) {
                if (modo == Modo::Roda) {
                    fase_ = Fase::Gira;
                    gx_ = x0_, gy_ = y0_;
                    vel_ = 0;
                    antes_ = agora - .03;
                } else if (std::hypot(dx, dy) >= APONTAR) {
                    s.tipo = Tipo::Apontou;
                    s.vizinho = direcao(-dx, -dy);
                    fase_ = Fase::Ignora;
                }
            } else {
                dir_ = std::fabs(dx) > std::fabs(dy) ? (dx < 0 ? Dir::Esquerda : Dir::Direita)
                                                     : (dy < 0 ? Dir::Cima : Dir::Baixo);
                fase_ = Fase::Arraste;
                andou_ = vel_ = 0;
                antes_ = agora;
                s.tipo = Tipo::Comecou;
                s.dir = dir_;
                return s;
            }
        } else if (no_rosto && agora - t0_ > DECIDIR_CARINHO) {
            fase_ = Fase::Carinho;
        }
    }
    if (fase_ == Fase::Gira) {
        const float n = casas(gx_, gy_, x_, y_), dt = float(agora - antes_);
        if (n != 0 && dt > .001f) {
            vel_ = .4f * vel_ + .6f * n / dt;
            gx_ = x_, gy_ = y_;
            antes_ = agora;
            s.tipo = Tipo::Girou;
            s.valor = n;
        } else if (dt > .12f) {
            vel_ = 0;
        }
    }
    if (fase_ == Fase::Arraste) {
        const float d = dir_ == Dir::Esquerda ? -dx : dir_ == Dir::Direita ? dx : dir_ == Dir::Cima ? -dy : dy;
        const float f = (d - ANDAR_MIN) / LADO;
        const float dt = float(agora - antes_);
        if (f != andou_ && dt > .001f) {  // só leituras novas: a falta de leitura não é dedo parado
            vel_ = .5f * vel_ + .5f * (f - andou_) / dt;
            andou_ = f;
            antes_ = agora;
        } else if (dt > .12f) {
            vel_ = 0;  // aí sim, parou
        }
        s.tipo = Tipo::Arrastou;
        s.valor = f;
    }
    s.carinho = fase_ == Fase::Carinho;
    return s;
}

// ---- Fotos ----

void deslizar(uint16_t* para, const uint16_t* a, const uint16_t* b, int w, Dir d, float avanco, bool por_cima) {
    int n = int(avanco * float(w) + .5f);
    n = n < 0 ? 0 : n > w ? w : n;
    const size_t px = sizeof(uint16_t);
    const auto copiar = [&](uint16_t* p, const uint16_t* de, int quantos) {
        if (quantos <= 0) return;
        if (de) std::memcpy(p, de, size_t(quantos) * px);
        else std::memset(p, 0, size_t(quantos) * px);
    };
    if (d == Dir::Cima) {
        copiar(para, a + n * w, (w - n) * w);
        copiar(para + (w - n) * w, por_cima && b ? b + (w - n) * w : b, n * w);
    } else if (d == Dir::Baixo) {
        copiar(para + n * w, por_cima ? a + n * w : a, (w - n) * w);
        copiar(para, b ? b + (w - n) * w : nullptr, n * w);
    } else {
        for (int y = 0; y < w; y++) {
            uint16_t* p = para + y * w;
            const uint16_t *la = a + y * w, *lb = b ? b + y * w : nullptr;
            if (d == Dir::Esquerda) {
                copiar(p, la + n, w - n);
                copiar(p + w - n, lb, n);
            } else {
                copiar(p + n, la, w - n);
                copiar(p, lb ? lb + w - n : nullptr, n);
            }
        }
    }
}

void girar(uint16_t* para, const uint16_t* de, int w, float angulo, int y0, int y1) {
    const int c = int(std::lround(std::cos(angulo) * 65536)), s = int(std::lround(std::sin(angulo) * 65536));
    const int meio = w - 1;  // em meios pixels
    for (int y = y0; y < y1; y++) {
        const int dy = 2 * y - meio;
        // começa em x = 0 e anda de pixel em pixel
        int sx = (meio * 32768) + (-meio * (c / 2) + dy * (s / 2)) + 32768;
        int sy = (meio * 32768) + (meio * (s / 2) + dy * (c / 2)) + 32768;
        uint16_t* p = para + y * w;
        for (int x = 0; x < w; x++, sx += c, sy -= s) {
            int px = sx >> 16, py = sy >> 16;
            px = px < 0 ? 0 : px >= w ? w - 1 : px;  // fora do círculo, que não aparece
            py = py < 0 ? 0 : py >= w ? w - 1 : py;
            p[x] = de[py * w + px];
        }
    }
}

}  // namespace telas
