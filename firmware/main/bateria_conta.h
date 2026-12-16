// Da tensão da bateria para a carga, sem nada de placa: roda igual no PC (testes/pc/teste_hora.cpp).
#pragma once

namespace bateria {

constexpr float CRITICA = 5;         // %: grava e dorme (handoff-idade-1512.md; faixa 3 a 8)
constexpr double CRITICA_POR = 60;   // s seguidos: um pico de consumo derruba a tensão por um instante

// Carga aproximada de uma LiPo de 1 célula pela tensão. Curva típica, ainda não medida na nossa.
inline float carga(float volts) {
    constexpr float T[][2] = {{3.30f, 0},  {3.50f, 5},  {3.60f, 10}, {3.68f, 20}, {3.74f, 30}, {3.78f, 40},
                              {3.82f, 50}, {3.88f, 60}, {3.95f, 70}, {4.02f, 80}, {4.10f, 90}, {4.18f, 100}};
    constexpr int N = sizeof(T) / sizeof(T[0]);
    if (volts <= T[0][0]) return 0;
    for (int i = 1; i < N; i++)
        if (volts < T[i][0]) return T[i - 1][1] + (T[i][1] - T[i - 1][1]) * (volts - T[i - 1][0]) / (T[i][0] - T[i - 1][0]);
    return 100;
}

// Dormindo nos 5%, a cada tanto: ligaram o carregador? `antes` = a conferência anterior (0 = nenhuma).
// Parada, a bateria se recupera um pouco sozinha; por isso só um salto entre conferências conta.
inline bool voltou(float antes, float agora) {
    return agora >= 3.75f || (antes >= 2.5f && agora - antes >= .06f);
}

class Conta {
public:
    // Uma leitura. `volts` < 2,5 = sem bateria ou leitura ruim: não vale.
    void leu(float volts, bool na_usb, double agora) {
        if (volts < 2.5f) {
            volts_ = 0;
            critica_desde_ = -1;
            return;
        }
        volts_ = volts_ > 0 ? volts_ + (volts - volts_) * .2f : volts;
        if (na_usb || porcento() > CRITICA) critica_desde_ = -1;
        else if (critica_desde_ < 0) critica_desde_ = agora;
    }
    bool tem() const { return volts_ > 0; }
    float volts() const { return volts_; }
    float porcento() const { return carga(volts_); }
    bool critica(double agora) const { return critica_desde_ >= 0 && agora - critica_desde_ >= CRITICA_POR; }

private:
    float volts_ = 0;
    double critica_desde_ = -1;
};

}  // namespace bateria
