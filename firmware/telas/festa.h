// A festa dos marcos de 7, 30 e 100 dias: estrelinhas por cima do rosto pronto, sem mexer no motor.
// Quanto maior o marco, mais estrelas; nos 100 dias, a borda também se acende.
#pragma once
#include <cstdint>

namespace telas {

constexpr double FESTA_S = 6;

inline int marco_de(int64_t dias) { return dias >= 100 ? 100 : dias >= 30 ? 30 : dias >= 7 ? 7 : 0; }

// Quais bichinhos já fizeram a festa, e de qual marco. Cabem os últimos 32; um mais antigo que saiu
// da lista faria a festa do último marco de novo, o que não estraga nada.
struct Festas {
    static constexpr int N = 32;
    struct {
        uint32_t dna, marco;
    } feitas[N];
    uint32_t prox;
    // true = é hora da festa, e já fica anotada.
    bool fazer(uint32_t dna, int marco);
};

// Desenha o instante `t` (0 a FESTA_S) sobre um quadro w x w em RGB565 com os bytes trocados.
void festa(uint16_t* quadro, int w, float t, int marco);

}  // namespace telas
