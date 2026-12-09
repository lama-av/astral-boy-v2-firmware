// Ouvidos do bichinho (etapa 5). Tradução de astral_ears.h da v1 (lama-av/astral-boy), com os
// mesmos números. A cada pedaço de 10 ms do microfone calcula só o volume, na hora, e esquece
// o som: nada é gravado nem enviado (regra 3 do CLAUDE.md).
//  - SUSTO: um pico bem mais alto que o último meio segundo, que some rápido (palma, porta
//    batendo, algo caindo). Voz começa alta e continua alta: não assusta.
//  - MÚSICA: som alto quase contínuo por vários segundos COM batida regular (o volume sobe e
//    desce num ritmo entre 75 e 200 batidas por minuto). Fala tem pausas e não tem ritmo fixo.
// Novo na v2: além de "tem música", diz o andamento (batidas por minuto) e quando cai uma
// batida, para o bichinho dançar no ritmo.
//
// C++ puro, sem nada de placa: roda igual no PC (testes/pc/teste_ouvidos.cpp).
#pragma once
#include <cstdint>

namespace ouvidos {

enum class Ouviu {
    Nada,
    Susto,        // barulho alto de repente
    Musica,       // tem música tocando (repete a cada 0,5 s enquanto durar)
    MusicaParou,  // 3 s sem música
};

class Ouvidos {
public:
    using Aviso = void (*)(const char* texto);
    explicit Ouvidos(Aviso aviso = nullptr);

    static constexpr int TAXA = 16000;          // amostras por segundo do microfone
    static constexpr int PEDACO = TAXA / 100;   // 10 ms

    // Um pedaço de 10 ms (PEDACO amostras). `agora` = fim do pedaço, em segundos.
    // `proprio_som` = o alto-falante está tocando: ele não se assusta nem dança com a própria voz.
    Ouviu pedaco(const int16_t* pcm, double agora, bool proprio_som);

    bool musica() const { return musica_; }
    float bpm() const { return bpm_; }          // andamento da música (0 = não sabe)
    double batida() const { return batida_; }   // instante (s) em que caiu uma batida

    // A cada 10 s, manda os números para calibrar (fundo, pico, % alto, batida).
    bool falar_numeros = false;

    // Números da v1 (públicos para o teste no PC).
    static constexpr int JANELA = 600;              // 6 s de volumes (10 ms cada)
    static constexpr int ANALISA_A_CADA = 50;       // analisa a música a cada 0,5 s
    static constexpr float SUSTO_RAZAO = 4.5f;      // susto: 4,5x acima do último meio segundo...
    static constexpr float SUSTO_MIN = 4000.0f;     // ...e acima deste volume
    static constexpr float MUSICA_RAZAO = 2.2f;     // música: 2,2x acima do fundo quieto...
    static constexpr float MUSICA_MIN = 900.0f;     // ...e acima deste volume
    static constexpr float MUSICA_ALTO = 0.65f;     // ...em 65% do tempo
    static constexpr float MUSICA_BATIDA = 0.22f;   // força mínima da batida (autocorrelação)

private:
    Ouviu analisar_musica(double agora);
    float volume(int k) const;  // k pedaços atrás (1 = o último)
    void avisar(const char* fmt, ...) const;

    Aviso aviso_;
    float env_[JANELA] = {};
    float ordenado_[JANELA];  // rascunho da análise (fora da pilha)
    int pos_ = 0;
    int pedacos_ = 0;
    float fundo_ = 0;  // barulho de fundo do ambiente quieto (0 = ainda não medido)
    float pico_log_ = 0, batida_log_ = 0, alto_log_ = 0;
    int acertos_ = 0, erros_ = 0;
    bool musica_ = false;
    float bpm_ = 0;
    double batida_ = 0;
    double ultimo_susto_ = -1e9;
    int candidato_ = 0;  // possível susto sendo conferido (som curto?)
    float candidato_pico_ = 0, candidato_antes_ = 0;
    double ultima_musica_ = -60;  // última vez que a música (dele ou de fora) parou
};

}  // namespace ouvidos
