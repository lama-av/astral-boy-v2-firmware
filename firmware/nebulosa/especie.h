// Formato de um bichinho exportado pelo editor Nebulosa (menu ⋯ > Exportar bichinho para o toy).
//
// O editor gera um arquivo C++ (por exemplo main/bichinho_teste.h) que preenche estas estruturas.
// Se o formato mudar dos dois lados, suba FORMATO aqui e TOY_FORMATO no editor, juntos:
// o static_assert do arquivo gerado avisa na compilação se eles ficarem diferentes.
//
// Unidades: as do editor (o rosto é um quadrado de 412 x 412, centro em 206, 206).
#pragma once
#include <cstdint>

#include "desenho.h"

namespace nebulosa {

inline constexpr int FORMATO = 1;

// ---- Eixos do rig, na mesma ordem do editor (RIG em editor/index.html) ----
enum Eixo : int {
    EYE_W, EYE_H, EYE_GAP, EYE_Y, EYE_ROUND, EYE_TILT, OPEN, HAPPY, AMP, FREQ, SPIKE, FLOW,
    PUPIL, SLIT, GAZE_X, GAZE_Y, MOUTH_W, MOUTH_OPEN, MOUTH_SMILE, MOUTH_Y, THIRD, BLUSH,
    N_EIXOS
};

inline constexpr const char* NOMES_EIXOS =
    "eyeW,eyeH,eyeGap,eyeY,eyeRound,eyeTilt,open,happy,amp,freq,spike,flow,"
    "pupil,slit,gazeX,gazeY,mouthW,mouthOpen,mouthSmile,mouthY,third,blush";

constexpr bool eixos_iguais(const char* a, const char* b = NOMES_EIXOS) {
    while (*a && *a == *b) {
        a++;
        b++;
    }
    return *a == *b;
}

// Como a pose mexe em cada eixo: multiplica (base * (1 + d)) ou soma (base + d), e os limites.
struct RegraEixo {
    bool multiplica;
    bool tem_limite;
    float minimo, maximo;
};

inline constexpr RegraEixo RIG[N_EIXOS] = {
    {true, false, 0, 0},     // eyeW
    {true, false, 0, 0},     // eyeH
    {true, false, 0, 0},     // eyeGap
    {false, false, 0, 0},    // eyeY
    {false, true, 2, 7},     // eyeRound
    {false, false, 0, 0},    // eyeTilt
    {false, true, 0, 1.2f},  // open
    {false, true, 0, 1},     // happy
    {false, true, 0, .4f},   // amp
    {false, true, 1, 30},    // freq
    {false, true, 0, 1},     // spike
    {false, true, 0, 6},     // flow
    {true, true, .08f, .95f},  // pupil
    {false, true, .2f, 1},   // slit
    {false, true, -1, 1},    // gazeX
    {false, true, -1, 1},    // gazeY
    {true, false, 0, 0},     // mouthW
    {false, true, 0, 1.6f},  // mouthOpen
    {false, true, -1, 1},    // mouthSmile
    {false, false, 0, 0},    // mouthY
    {false, true, 0, 1},     // third
    {false, true, 0, 1},     // blush
};

// Extras de uma pose (faixa "Rosto inteiro" do editor).
enum Extra : int { FACE_X, FACE_Y, FACE_S, FACE_R, FX_FORCA, N_EXTRAS };

// Lugares onde entra uma forma desenhada.
enum Slot : int { SLOT_OLHO, SLOT_BOCA, SLOT_PUPILA, SLOT_BOCHECHA, N_SLOTS };

inline constexpr int PONTOS_FORMA = 96;  // NPTS do editor
inline constexpr int MAX_FX = 4;

// Efeitos das formas desenhadas (TOY_FX no editor, mesma ordem).
enum TipoFx : int {
    FX_ONDA, FX_ESPINHOS, FX_SERRA, FX_QUADRADA, FX_TRIANGULO, FX_BOLHA, FX_RUIDO, FX_TREMIDO,
    FX_PULSO, FX_SQUASH, FX_GELATINA, FX_DERRETER, FX_BALANCO, FX_GIRAR, FX_PIXEL
};

// Um efeito, já com a variação deste bichinho aplicada (fase = deslocamento no tempo).
struct Fx {
    int tipo;
    float amp, freq, vel, escala, larg, passo, fps, desloc, fase;
};

// Repouso: um vai e vem pequeno que a forma faz em qualquer emoção.
enum Repouso : int { REPOUSO_NENHUM, REPOUSO_RESPIRAR, REPOUSO_FLUTUAR, REPOUSO_BALANCAR };

struct Forma {
    desenho::Ponto pts[PONTOS_FORMA];    // contorno normalizado (cabe em -1..1)
    desenho::Ponto pts_m[PONTOS_FORMA];  // o mesmo, espelhado (olho direito)
    bool traco_estilo;                   // true: desenha só a linha; false: preenche
    float traco;                         // largura da linha, proporcional ao tamanho
    bool pupila;                         // a pupila continua aparecendo por cima
    bool espelhar;                       // usa pts_m do outro lado
    float gap;                           // multiplica a distância entre os olhos
    int n_fx;
    Fx fx[MAX_FX];
    int repouso;
    float repouso_amp;
};

struct Pose {
    const char* id;
    const char* nome;
    float d[N_EIXOS];       // quanto a pose muda em cada eixo
    float extras[N_EXTRAS];
    int8_t formas[N_SLOTS];  // forma de cada lugar nesta pose; -1 = desenho do editor (procedural)
};

struct Personalidade {
    float tempo, mola, exag, restless, blink;
};

struct Bochecha {
    int forma;  // 0 redonda, 1 deitada, 2 em pé
    float tamanho, angulo, fora;
    desenho::Cor cor, cor2;  // esquerda, direita
};

struct Bichinho {
    const char* codigo;
    float base[N_EIXOS];  // rosto neutro
    float fase;           // fase da onda do contorno do olho
    Personalidade pers;
    desenho::Cor fundo, olho, pupila, pupila2;
    bool tem_pupila2;
    desenho::Cor boca, fav;
    Bochecha bochecha;
    bool ciclope, terceiro;
    float olho_d_escala;   // tamanho do olho direito (heterocromia/diferentes)
    float olho_d_redondo;  // -1: igual ao esquerdo
    int forma_boca;        // 0, 1 ou 2 (boca procedural)
    int8_t slots[N_SLOTS];  // forma de cada lugar no rosto neutro; -1 = procedural
    const Forma* formas;
    int n_formas;
    const Pose* poses;
    int n_poses;
};

}  // namespace nebulosa
