#include "passos.h"

#include <cmath>

namespace jornada {

void Passos::amostra(float ax, float ay, float az, double agora) {
    const float g = std::sqrt(ax * ax + ay * ay + az * az);
    if (!iniciado_) {
        iniciado_ = true;
        liso_ = media_ = g;
        antes_ = agora;
        return;
    }
    float dt = float(agora - antes_);
    antes_ = agora;
    if (dt <= 0) return;
    if (dt > .1f) dt = .1f;
    liso_ += (g - liso_) * (1 - std::exp(-dt / .06f));
    media_ += (g - media_) * (1 - std::exp(-dt / 1.f));
    const float d = liso_ - media_;
    if (no_alto_) {
        if (d < DESCEU) no_alto_ = false;
        return;
    }
    if (d < SUBIU) return;
    no_alto_ = true;
    const double t = agora - ultimo_;
    ultimo_ = agora;
    // Rápido demais (chacoalhar, vibração), devagar demais ou fora do ritmo: começa de novo.
    if (t < MAIS_RAPIDO || t > MAIS_LENTO || (seguidos_ > 1 && std::fabs(t - ritmo_) > .4 * ritmo_)) {
        seguidos_ = 1;
        return;
    }
    ritmo_ = seguidos_ > 1 ? .7 * ritmo_ + .3 * t : t;
    if (++seguidos_ == SEGUIDOS) total_ += SEGUIDOS;
    else if (seguidos_ > SEGUIDOS) total_++;
}

}  // namespace jornada
