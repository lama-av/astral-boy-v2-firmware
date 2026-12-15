// A conta do tempo de vida, sem nada de placa: roda igual no PC (testes/pc/teste_vida.cpp).
// Fonte: docs/origem/handoff-idade-1512.md.
#pragma once
#include <cstdint>

namespace vida {

constexpr uint32_t GRAVA_VIDA_S = 900;  // s entre gravações: um corte seco perde no máximo isto

// Quanto o toy dormiu, em segundos. `placa_*` = relógio da placa (cristal, preciso) ao dormir e ao
// acordar; 0 = não valia. `chip_s` = o que o relógio interno do ESP32 contou: erra alguns por
// cento, mas serve de reserva e para desconfiar do outro.
inline uint32_t dormido(uint32_t placa_antes, uint32_t placa_depois, uint32_t chip_s) {
    if (!placa_antes || !placa_depois || placa_depois < placa_antes) return chip_s;
    const uint32_t d = placa_depois - placa_antes, folga = chip_s / 5 + 5;
    return d > chip_s + folga || d + folga < chip_s ? chip_s : d;
}

class Conta {
public:
    void comecar(uint32_t guardado) { base_ = gravado_ = guardado; }
    uint32_t total(double ligado_s) const { return base_ + uint32_t(ligado_s); }
    bool hora_de_gravar(double ligado_s) const { return total(ligado_s) - gravado_ >= GRAVA_VIDA_S; }
    void gravou(uint32_t t) { gravado_ = t; }

private:
    uint32_t base_ = 0, gravado_ = 0;
};

}  // namespace vida
