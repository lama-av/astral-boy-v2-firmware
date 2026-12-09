// Sons do bichinho (etapa 5): sintetizados na hora, sem arquivos de áudio.
// Tradução de astral_music.h (BootJingle, Dance) e dos sons de astral_pet.h (StartleSound,
// CuddleSound) da v1 (lama-av/astral-boy), com as mesmas notas e os mesmos volumes.
//
// C++ puro, sem nada de placa: roda igual no PC (testes/pc/teste_sons.cpp grava os sons em .wav
// para ouvir).
#pragma once
#include <cstdint>

namespace sons {

enum class Som {
    Jingle,   // "tô pronto!": arpejo de 6 notas (ao ligar e quando o dono volta)
    Susto,    // "Iiih!": gritinho rápido subindo
    Carinho,  // "uuuh~" subindo com tremidinha e dois brilhinhos
    Danca,    // a música da dança: 8 compassos a 140 batidas por minuto (~14 s)
};

const char* nome(Som s);

// Música da dança (v1): 140 batidas por minuto, 8 compassos de 4 tempos.
constexpr int DANCA_BPM = 140;
constexpr int DANCA_COMPASSOS = 8;

class Sintetizador {
public:
    // `taxa` = amostras por segundo da saída.
    explicit Sintetizador(int taxa, uint32_t semente = 1);

    // Começa um som (o que estava tocando para).
    void tocar(Som s);
    void parar();
    bool tocando() const { return tocando_; }
    Som som() const { return som_; }

    // Duração do som em segundos.
    double duracao(Som s) const;

    // Escreve `n` amostras do som em `saida`. Depois do fim escreve zeros e para.
    // Devolve quantas amostras eram som.
    int gerar(int16_t* saida, int n);

    // Volume geral (1 = os números da v1). A v1 tocava a 70% no XiaoZhi, que vira 0,49.
    float volume = .49f;

private:
    float amostra();  // a próxima amostra do som atual, sem volume
    float sen(float ciclos) const;
    float ruido();

    int taxa_;
    uint32_t sorteio_;
    bool tocando_ = false;
    Som som_ = Som::Jingle;
    int64_t i_ = 0;      // amostra atual do som
    int64_t total_ = 0;  // amostras do som
    // fases (em ciclos) e memória dos osciladores
    float fase_ = 0, lead_ = 0, baixo_ = 0, bumbo_ = 0, chimbal_ = 0;
    int nota_ = -1;  // nota atual do jingle (para zerar a fase na troca, como a v1)
};

}  // namespace sons
