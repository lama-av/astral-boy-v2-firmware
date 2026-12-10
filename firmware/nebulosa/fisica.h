// Física do rosto: tradução do stepPhysics() do editor Nebulosa. Olhos e boca são corpos soltos
// presos pela moldura (a borda da tela): batem um no outro, quicam na borda e amassam na batida.
// As pupilas rolam dentro do olho e as bochechas deslizam pela borda. Parado, molas levam tudo de
// volta ao lugar.
//
// No editor, o "aparelho" é sacudido de mentira (botão Chacoalhar) e a gravidade é um botão. No
// toy, as duas forças vêm do acelerômetro de verdade:
//   gravidade (gx, gy): para onde é "baixo" na tela;
//   tranco (ax, ay):    a aceleração do aparelho (os corpos ficam para trás).
// Unidades do rosto (quadrado de 412) por segundo², y para baixo, como no editor.
//
// C++ puro: roda igual na placa e no PC.
#pragma once
#include "especie.h"

namespace nebulosa {

// Quanto cada parte saiu do lugar (o que o desenho usa).
struct Corpo {
    float x = 0, y = 0;  // deslocamento
    float sq = 0, na = 0;  // amassado (0 a 0,7) e a direção dele
};
struct EstadoFisica {
    Corpo L, R, M;          // olho esquerdo (ou o único, no ciclope), olho direito, boca
    float pL[2] = {0, 0}, pR[2] = {0, 0};  // pupilas
    float CL[2] = {0, 0}, CR[2] = {0, 0};  // bochechas
};

class Fisica {
public:
    static constexpr float GRAV = 1800;   // editor: GRAV
    static constexpr float BORDA = 201;   // editor: BORDER
    // Arrasto das peças soltas (o editor usa 0,8; 1,2; 0,6). Menor = o chacoalhar fica mais nítido.
    static constexpr float ARRASTO_SOLTO = .35f;
    static constexpr float ARRASTO_PUPILA_SOLTA = .6f;
    static constexpr float ARRASTO_BOCHECHA_SOLTA = .35f;

    explicit Fisica(const Bichinho& b) : b_(b) {}

    // As forças deste momento. `livre` = soltos (sem molas): sacudindo, ou com a gravidade ligada.
    // (ix, iy) = inclinação: preso nas molas, o rosto "pesa" para o lado de baixo com essa força.
    void sentir(float gx, float gy, float ax, float ay, bool livre, float ix = 0, float iy = 0) {
        gx_ = gx, gy_ = gy, ax_ = ax, ay_ = ay, livre_ = livre, ix_ = ix, iy_ = iy;
    }

    // Anda `dt` segundos. `v` = eixos do rosto deste momento, `tempo` = relógio do animador.
    void passo(float dt, const float v[N_EIXOS], float tempo);

    const EstadoFisica& estado() const { return saida_; }
    // Tudo no lugar (o desenho pode pular a física e sair igual ao editor sem física).
    bool em_repouso() const;

private:
    struct Massa {
        float x = 0, y = 0, vx = 0, vy = 0, sq = 0, na = 0;
        bool iniciada = false;
    };
    struct Pupila {
        float x = 0, y = 0, vx = 0, vy = 0;
    };
    struct Deslize {
        float th = 0, w = 0;
        bool iniciada = false;
    };

    const Bichinho& b_;
    float gx_ = 0, gy_ = 0, ax_ = 0, ay_ = 0, ix_ = 0, iy_ = 0;
    bool livre_ = false;
    float ultimo_livre_ = -9;
    Massa massa_[3];  // L, R, M
    Pupila pupila_[2];
    Deslize bochecha_[2];  // CL, CR
    EstadoFisica saida_;
};

}  // namespace nebulosa
