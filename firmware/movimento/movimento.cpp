#include "movimento.h"

#include <cmath>
#include <cstdarg>
#include <cstdio>

namespace movimento {

namespace {

float limitar(float v, float a, float b) { return v < a ? a : (v > b ? b : v); }

// suaviza `v` em direção a `alvo` com constante de tempo `tau`
void suavizar(float& v, float alvo, float dt, float tau) { v += (alvo - v) * (1.f - std::exp(-dt / tau)); }

int maior_eixo(const float v[3], float& valor) {
    int k = 0;
    for (int i = 1; i < 3; i++)
        if (std::fabs(v[i]) > std::fabs(v[k])) k = i;
    valor = v[k];
    return k;
}

}  // namespace

const char* nome(Gesto g) {
    switch (g) {
        case Gesto::Nada: return "nada";
        case Gesto::Sacudiu: return "sacudiu";
        case Gesto::Caiu: return "caiu";
        case Gesto::Batida: return "batida";
        case Gesto::Virou: return "virou";
        case Gesto::Levantou: return "levantou";
    }
    return "?";
}

bool calcular_eixos(const float em_pe[3], const float deitado[3], Eixos& saida) {
    float vy, vz;
    const int ky = maior_eixo(em_pe, vy), kz = maior_eixo(deitado, vz);
    if (ky == kz || std::fabs(vy) < .75f || std::fabs(vz) < .75f) return false;
    // vetores unitários (nos eixos do sensor) da tela y e da tela z; x = y × z
    int y[3] = {0, 0, 0}, z[3] = {0, 0, 0}, x[3];
    y[ky] = vy > 0 ? 1 : -1;
    z[kz] = vz > 0 ? 1 : -1;
    x[0] = y[1] * z[2] - y[2] * z[1];
    x[1] = y[2] * z[0] - y[0] * z[2];
    x[2] = y[0] * z[1] - y[1] * z[0];
    const int* v[3] = {x, y, z};
    for (int t = 0; t < 3; t++)
        for (int s = 0; s < 3; s++)
            if (v[t][s]) saida.e[t] = int8_t((s + 1) * v[t][s]);
    return true;
}

Amostra na_tela(const Amostra& c, const Eixos& eixos) {
    const float a[3] = {c.ax, c.ay, c.az}, g[3] = {c.gx, c.gy, c.gz};
    float ra[3], rg[3];
    for (int t = 0; t < 3; t++) {
        const int e = eixos.e[t], k = (e < 0 ? -e : e) - 1;
        const float s = e < 0 ? -1.f : 1.f;
        ra[t] = s * a[k];
        rg[t] = s * g[k];
    }
    return {ra[0], ra[1], ra[2], rg[0], rg[1], rg[2]};
}

Movimento::Movimento(Aviso aviso) : aviso_(aviso) {}

void Movimento::avisar(const char* fmt, ...) const {
    if (!aviso_) return;
    char texto[200];
    va_list args;
    va_start(args, fmt);
    std::vsnprintf(texto, sizeof(texto), fmt, args);
    va_end(args);
    aviso_(texto);
}

Gesto Movimento::amostra(const Amostra& s, double agora) {
    // Mediana das 3 últimas leituras: uma leitura sozinha fora do normal (fio mexendo, ruído) some;
    // um tranco de verdade dura várias leituras e passa.
    const float novo[3] = {s.ax, s.ay, s.az};
    float a[3];
    for (int i = 0; i < 3; i++) {
        if (!iniciado_) ultimas_[0][i] = ultimas_[1][i] = novo[i];
        const float x = ultimas_[0][i], y = ultimas_[1][i], z = novo[i];
        a[i] = std::fmax(std::fmin(x, y), std::fmin(std::fmax(x, y), z));
        ultimas_[0][i] = y;
        ultimas_[1][i] = z;
    }
    for (int i = 0; i < 3; i++) leitura_[i] = a[i];
    if (!iniciado_) {
        iniciado_ = true;
        for (int i = 0; i < 3; i++) rapido_[i] = peso_[i] = a[i];
        if (std::hypot(a[0], a[1]) < EM_PE) normal_[0] = a[0], normal_[1] = a[1];  // ligou deitado
        antes_ = agora;
        return Gesto::Nada;
    }
    const float dt = limitar(float(agora - antes_), 0.f, .1f);
    antes_ = agora;
    if (dt <= 0) return Gesto::Nada;

    float tranco2 = 0, seco[3];  // seco = o tranco contra o peso de antes dele
    for (int i = 0; i < 3; i++) {
        seco[i] = a[i] - peso_[i];
        suavizar(rapido_[i], a[i], dt, TAU_RAPIDO);
        suavizar(peso_[i], a[i], dt, TAU_PESO);
        const float d = a[i] - peso_[i];
        tranco2 += d * d;
    }
    const float tranco = std::sqrt(tranco2);
    const float total = std::sqrt(a[0] * a[0] + a[1] * a[1] + a[2] * a[2]);
    suavizar(agitacao_, tranco, dt, .3f);

    // INCLINAÇÃO: em pé, o normal é "em pé reto" (o peso todo no y da tela); deitado, o normal vai
    // se acostumando devagar com a posição em que ele ficou.
    const float no_plano = std::hypot(peso_[0], peso_[1]);
    if (no_plano > EM_PE) {
        normal_[0] = 0;
        normal_[1] = virado_ ? -no_plano : no_plano;  // virado, o rosto também gira: o normal é o contrário
    } else {
        suavizar(normal_[0], peso_[0], dt, TAU_NORMAL);
        suavizar(normal_[1], peso_[1], dt, TAU_NORMAL);
    }
    inclina_[0] = peso_[0] - normal_[0];
    inclina_[1] = peso_[1] - normal_[1];

    // OLHAR: o "para baixo" (o contrário do que o sensor lê) mudou; os olhos vão para lá. Num
    // tranco para a direita, o sensor lê +x: os olhos ficam para trás. Inclinado, ficam lá.
    olhar_x_ = limitar(-GANHO_OLHAR * (rapido_[0] - peso_[0]) - GANHO_INCLINA * inclina_[0], -1, 1);
    olhar_y_ = limitar(GANHO_OLHAR * (rapido_[1] - peso_[1]) + GANHO_INCLINA * inclina_[1], -1, 1);

    // CHACOALHANDO: num eixo, o tranco passa forte para um lado e logo depois forte para o outro
    // (uma "virada"). Várias viradas seguidas = chacoalhando.
    for (int i = 0; i < 3; i++) {
        const float d = a[i] - peso_[i];
        if (std::fabs(d) < CHACO_PICO) continue;
        const int s = d > 0 ? 1 : -1;
        if (s != sentido_[i] && agora - sentido_em_[i] < CHACO_VOLTA) {
            for (int k = 0; k < CHACO_VIRADAS - 1; k++) viradas_[k] = viradas_[k + 1];
            viradas_[CHACO_VIRADAS - 1] = agora;
        }
        sentido_[i] = s;
        sentido_em_[i] = agora;
    }
    const bool chacoalhava = chacoalhando_;
    chacoalhando_ = agora - viradas_[0] <= CHACO_JANELA && agora - viradas_[CHACO_VIRADAS - 1] <= CHACO_VOLTA;
    if (chacoalhando_ != chacoalhava) avisar(chacoalhando_ ? "Movimento: chacoalhando (solta o rosto)" : "Movimento: parou de chacoalhar");

    Gesto g = Gesto::Nada;

    // CAIU: quase sem peso por um tempinho
    if (total < QUEDA_G) {
        if (sem_peso_desde_ < 0) sem_peso_desde_ = agora;
        if (!caiu_ && agora - sem_peso_desde_ >= QUEDA_TEMPO && agora - ultima_queda_ > QUEDA_DESCANSO) {
            caiu_ = true;
            ultima_queda_ = agora;
            batida_em_ = -1;
            avisar("Movimento: caindo! (%.2f g por %.0f ms)", total, (agora - sem_peso_desde_) * 1000);
            g = Gesto::Caiu;
        }
    } else if (total > .8f) {
        sem_peso_desde_ = -1;
        caiu_ = false;
    }

    // SACUDIU: trancos fortes, cada um para o lado contrário do anterior
    for (int i = 0; i < 3; i++) {
        auto& t = trancos_[i];
        if (std::fabs(seco[i]) < SACUDIR_PICO) continue;
        const int lado = seco[i] > 0 ? 1 : -1;
        if (lado == t.sentido && agora - t.em[SACUDIR_PICOS - 1] < SACUDIR_JANELA) continue;
        t.sentido = lado;
        for (int k = 0; k < SACUDIR_PICOS - 1; k++) t.em[k] = t.em[k + 1];
        t.em[SACUDIR_PICOS - 1] = agora;
        if (agora - t.em[0] <= SACUDIR_JANELA && agora - ultimo_sacudir_ > SACUDIR_DESCANSO && g == Gesto::Nada) {
            ultimo_sacudir_ = agora;
            batida_em_ = -1;
            avisar("Movimento: sacudido demais! (%d trancos em %.1f s)", SACUDIR_PICOS, agora - t.em[0]);
            g = Gesto::Sacudiu;
        }
    }

    // BATIDA: uma mexida curta e forte, com sossego antes e depois
    if (tranco > MEXIDA) {
        if (!mexendo_) {
            mexendo_ = true;
            mexida_inicio_ = agora;
            sossego_antes_ = agora - mexida_fim_;
            mexida_pico_ = 0;
            batida_em_ = -1;  // mexeu de novo antes de conferir: não era batida
        }
        if (tranco > mexida_pico_) mexida_pico_ = tranco;
    } else if (mexendo_) {
        mexendo_ = false;
        mexida_fim_ = agora;
        if (mexida_pico_ > BATIDA_PICO && sossego_antes_ > BATIDA_SOSSEGO && agora - mexida_inicio_ < BATIDA_CURTA &&
            !caiu_)
            batida_em_ = agora;
    }
    if (batida_em_ >= 0 && agora - batida_em_ >= BATIDA_CONFERE) {
        batida_em_ = -1;
        if (g == Gesto::Nada && agora - ultimo_sacudir_ > 1) {
            avisar("Movimento: batidinha (%.1f g)", mexida_pico_);
            g = Gesto::Batida;
        }
    }

    // VIROU: de cabeça para baixo
    if (peso_[1] < VIRADO_Y) {
        if (virado_desde_ < 0) virado_desde_ = agora;
        if (!virado_ && agora - virado_desde_ >= VIRADO_TEMPO) {
            virado_ = true;
            if (g == Gesto::Nada) {
                avisar("Movimento: de cabeca para baixo ha %.0f s", VIRADO_TEMPO);
                g = Gesto::Virou;
            }
        }
    } else if (peso_[1] > -.3f) {
        virado_desde_ = -1;
        virado_ = false;
    }

    // TELA PARA BAIXO: na mesa. Imóvel, para não apagar na mão de quem olha o toy deitado na cama.
    if (peso_[2] < BRUCO_Z && (bruco_ || agitacao_ < BRUCO_QUIETO)) {
        if (bruco_desde_ < 0) bruco_desde_ = agora;
        if (!bruco_ && agora - bruco_desde_ >= BRUCO_TEMPO) {
            bruco_ = true;
            avisar("Movimento: tela para baixo");
        }
    } else {
        bruco_desde_ = -1;
        if (bruco_ && peso_[2] > BRUCO_Z + .2f) {
            bruco_ = false;
            avisar("Movimento: desvirou a tela");
        }
    }

    // LEVANTOU: de baixo para a frente do rosto
    if (peso_[1] < (abaixado_desde_ < 0 ? ABAIXADO_Y : ABAIXADO_Y + .2f) && peso_[2] < ABAIXADO_Z) {
        if (abaixado_desde_ < 0) abaixado_desde_ = agora;
        if (agora - abaixado_desde_ >= ABAIXADO_TEMPO) abaixado_em_ = agora;
        olhando_desde_ = -1;
    } else {
        abaixado_desde_ = -1;
        const bool olhando = peso_[1] > OLHANDO_Y && std::fabs(peso_[0]) < OLHANDO_X && agitacao_ < OLHANDO_QUIETO;
        if (!olhando) olhando_desde_ = -1;
        else if (olhando_desde_ < 0) olhando_desde_ = agora;
        if (abaixado_em_ >= 0 && olhando && agora - olhando_desde_ >= OLHANDO_TEMPO) {
            const double levou = olhando_desde_ - abaixado_em_;
            abaixado_em_ = -1;
            const bool vale = levou <= LEVANTAR_TEMPO && agora - ultimo_sacudir_ > 5;
            avisar("Movimento: levantou em %.1f s%s", levou, vale ? "" : " (nao conta: devagar ou tonto)");
            if (vale && g == Gesto::Nada) g = Gesto::Levantou;
        }
    }

    if (falar_numeros && agora >= prox_numeros_) {
        prox_numeros_ = agora + .5;
        avisar("acel x %+.2f y %+.2f z %+.2f g (total %.2f) | giro x %+4.0f y %+4.0f z %+4.0f | tranco %.2f | "
               "inclina %+.2f %+.2f | olhos %+.2f %+.2f",
               s.ax, s.ay, s.az, total, s.gx, s.gy, s.gz, tranco, inclina_[0], inclina_[1], olhar_x_, olhar_y_);
    }
    return g;
}

}  // namespace movimento
