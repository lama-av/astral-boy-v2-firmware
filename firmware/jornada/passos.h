// Contador de passos por programa, para a placa cujo sensor não conta sozinho. Cada passo é um
// sobe e desce no tamanho da aceleração, então não importa como o toy está no bolso.
// Só vale depois de SEGUIDOS passos no mesmo ritmo; aí os primeiros também contam.
// C++ puro: roda igual na placa e no PC.
#pragma once
#include <cstdint>

namespace jornada {

class Passos {
public:
    // Uma leitura do acelerômetro, em g, umas 100 vezes por segundo.
    void amostra(float ax, float ay, float az, double agora);
    uint32_t total() const { return total_; }
    bool andando(double agora) const { return seguidos_ >= SEGUIDOS && agora - ultimo_ < MAIS_LENTO; }

    static constexpr int SEGUIDOS = 8;
    static constexpr float SUBIU = .07f, DESCEU = -.04f;             // g em volta da média
    static constexpr double MAIS_RAPIDO = .27, MAIS_LENTO = 1.3;     // s entre dois passos

private:
    bool iniciado_ = false, no_alto_ = false;
    float liso_ = 1, media_ = 1;
    double antes_ = 0, ultimo_ = -9, ritmo_ = 0;
    int seguidos_ = 0;
    uint32_t total_ = 0;
};

}  // namespace jornada
