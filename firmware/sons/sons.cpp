// Sons do bichinho: ver sons.h. As contas são as da v1, amostra por amostra.
#include "sons.h"

#include <cmath>

namespace sons {

namespace {

constexpr float PI = 3.14159265f;
constexpr int N_TABELA = 1024;

// Seno por tabela (v1): bem mais leve que std::sin a cada amostra.
struct Tabela {
    float v[N_TABELA];
    Tabela() {
        for (int i = 0; i < N_TABELA; i++) v[i] = std::sin(2 * PI * i / N_TABELA);
    }
};
const Tabela TABELA;

float midi(float n) { return 440.0f * std::pow(2.0f, (n - 69) / 12.0f); }
inline float minf(float a, float b) { return a < b ? a : b; }
inline float maxf(float a, float b) { return a > b ? a : b; }

// Jingle (v1 BootJingle): Dó Mi Sol, Mi Sol, Dó agudo longo.
constexpr float JINGLE_NOTAS[6] = {72, 76, 79, 76, 79, 84};
constexpr float JINGLE_SEG[6] = {0.12f, 0.12f, 0.16f, 0.12f, 0.16f, 0.55f};

// Dança (v1 SongSample): melodia em semínimas (0 = pausa) e baixo. Acordes C, Am, Dm, G, C, Am, G, C.
constexpr int DANCA_MELODIA[DANCA_COMPASSOS][4] = {
    {76, 79, 84, 79}, {81, 79, 76, 72}, {74, 77, 81, 77}, {79, 77, 74, 71},
    {76, 79, 84, 79}, {81, 84, 88, 84}, {86, 83, 79, 77}, {84, 79, 84, 0}};
constexpr int DANCA_BAIXO[DANCA_COMPASSOS] = {48, 45, 50, 43, 48, 45, 43, 48};

}  // namespace

const char* nome(Som s) {
    switch (s) {
        case Som::Jingle: return "jingle";
        case Som::Susto: return "susto";
        case Som::Carinho: return "carinho";
        case Som::Danca: return "danca";
    }
    return "?";
}

Sintetizador::Sintetizador(int taxa, uint32_t semente) : taxa_(taxa), sorteio_(semente ? semente : 1) {}

double Sintetizador::duracao(Som s) const {
    const int r = taxa_;
    switch (s) {
        case Som::Jingle: {
            int64_t n = 0;
            for (float seg : JINGLE_SEG) n += int(r * seg);
            return double(n) / r;
        }
        case Som::Susto: return double(r * 180 / 1000) / r;
        case Som::Carinho: return double(r * 420 / 1000 + 2 * (r * 260 / 1000)) / r;
        case Som::Danca: return double(int64_t(r * 60 / DANCA_BPM) * 4 * DANCA_COMPASSOS) / r;
    }
    return 0;
}

void Sintetizador::tocar(Som s) {
    som_ = s;
    i_ = 0;
    total_ = int64_t(duracao(s) * taxa_ + .5);
    fase_ = lead_ = baixo_ = bumbo_ = chimbal_ = 0;
    nota_ = -1;
    tocando_ = true;
}

void Sintetizador::parar() { tocando_ = false; }

float Sintetizador::sen(float ciclos) const {
    ciclos -= float(int(ciclos));
    if (ciclos < 0) ciclos += 1;
    return TABELA.v[int(ciclos * N_TABELA) & (N_TABELA - 1)];
}

float Sintetizador::ruido() {  // -1 a 1, como esp_random() % 2001 da v1
    uint32_t x = sorteio_;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    sorteio_ = x;
    return float(int32_t(x % 2001) - 1000) / 1000.0f;
}

float Sintetizador::amostra() {
    const int r = taxa_;
    const int64_t i = i_;
    switch (som_) {
        case Som::Jingle: {  // v1 AddNote: seno + harmônicos ímpares, ataque rápido e caída suave
            int64_t ini = 0;
            int nota = 0;
            int conta = int(r * JINGLE_SEG[0]);
            while (nota < 5 && i >= ini + conta) {
                ini += conta;
                nota++;
                conta = int(r * JINGLE_SEG[nota]);
            }
            if (nota != nota_) {
                nota_ = nota;
                fase_ = 0;
            }
            const int j = int(i - ini);
            fase_ += midi(JINGLE_NOTAS[nota]) / r;
            const float k = float(j) / conta;
            const float env = minf(1.0f, j / (r * 0.004f)) * (1.0f - 0.7f * k) * minf(1.0f, (conta - j) / (r * 0.01f));
            const float v = sen(fase_) + 0.25f * sen(3 * fase_) + 0.1f * sen(5 * fase_);
            return v * 4000.0f * env;
        }
        case Som::Susto: {  // v1 StartleSound: 180 ms subindo de 700 a 1600 Hz
            const int conta = r * 180 / 1000;
            const float k = float(i) / conta;
            const float hz = 700.0f + 900.0f * k;
            fase_ += 2 * 3.14159f * hz / r;
            const float env = minf(1.0f, i / (r * 0.005f)) * (1.0f - k * 0.6f);
            return std::sin(fase_) * 5000.0f * env;
        }
        case Som::Carinho: {  // v1 CuddleSound
            const int coo = r * 420 / 1000;
            const int brilho = r * 260 / 1000;
            if (i < coo) {
                const float t = float(i) / coo;
                float hz = 440.0f + 420.0f * t * t;                      // sobe de 440 até 860 Hz
                hz *= 1.0f + 0.03f * std::sin(2 * PI * 9.0f * i / r);   // tremidinha
                fase_ += 2 * PI * hz / r;
                const float env = minf(1.0f, t * 8.0f) * (1.0f - 0.6f * t);
                const float trem = 0.8f + 0.2f * std::sin(2 * PI * 22.0f * i / r);  // ronronado
                return (std::sin(fase_) + 0.25f * std::sin(2 * fase_)) * 5200.0f * env * trem;
            }
            const int64_t j = i - coo;
            const float hz = j < brilho ? 1318.5f : 1760.0f;
            const int jj = int(j < brilho ? j : j - brilho);
            const float s = float(jj) / r;
            const float env = std::exp(-9.0f * s) * minf(1.0f, jj / (r * 0.004f));
            const float v = std::sin(2 * PI * hz * s) + 0.3f * std::sin(2 * PI * hz * 2.76f * s);
            return v * 3000.0f * env;
        }
        case Som::Danca: {  // v1 SongSample: melodia + baixo + bumbo + chimbal
            const int batida_len = r * 60 / DANCA_BPM;
            const int indice = int(i / batida_len);
            const int compasso = (indice / 4) % DANCA_COMPASSOS;
            const int tempo = indice % 4;
            const int j = int(i % batida_len);
            const float t = float(j) / r;
            const float k = float(j) / batida_len;
            float v = 0;
            const int nota = DANCA_MELODIA[compasso][tempo];
            if (nota > 0) {
                lead_ += midi(float(nota)) / r;
                if (lead_ >= 1) lead_ -= 1;
                const float env = minf(1.0f, j / (r * 0.004f)) * (1.0f - 0.55f * k);
                v += (sen(lead_) + 0.3f * sen(3 * lead_)) * 3200.0f * env;
            }
            const float baixo_hz = midi(float(DANCA_BAIXO[compasso] + (tempo % 2 == 1 ? 12 : 0)));  // pula oitava
            baixo_ += baixo_hz / r;
            if (baixo_ >= 1) baixo_ -= 1;
            const float baixo_env = minf(1.0f, j / (r * 0.003f)) * (k < 0.8f ? 1.0f : (1 - k) * 5);
            v += sen(baixo_) * 2600.0f * baixo_env;
            if ((tempo == 0 || tempo == 2) && t < 0.12f) {  // bumbo: seno grave descendo
                bumbo_ += maxf(120.0f - 600.0f * t, 45.0f) / r;
                v += sen(bumbo_) * 6000.0f * (1.0f - t / 0.12f) * (1.0f - t / 0.12f);
            } else {
                bumbo_ = 0;
            }
            const float meio = t - (60.0f / DANCA_BPM) / 2;  // chimbal no contratempo
            if (meio >= 0 && meio < 0.03f) {
                const float n = ruido();
                const float hp = n - chimbal_;
                chimbal_ = n;
                v += hp * 1300.0f * (1 - meio / 0.03f);
            }
            return v;
        }
    }
    return 0;
}

int Sintetizador::gerar(int16_t* saida, int n) {
    int feitas = 0;
    for (int k = 0; k < n; k++) {
        if (!tocando_ || i_ >= total_) {
            tocando_ = false;
            saida[k] = 0;
            continue;
        }
        float v = amostra();
        i_++;
        feitas++;
        v = v > 32000.f ? 32000.f : (v < -32000.f ? -32000.f : v);  // v1: limita antes do volume
        saida[k] = int16_t(v * volume);
    }
    return feitas;
}

}  // namespace sons
