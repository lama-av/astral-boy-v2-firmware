// Rosto de um bichinho: transforma o estado do momento (eixos, piscada, formas) numa lista de
// desenho (desenho::Lista). É a tradução de faceAt / eye / mouth / cheeks / fxPts do editor
// Nebulosa (editor/index.html), sem física. C++ puro: roda igual na placa e no PC.
#pragma once
#include <cstdint>

#include "desenho.h"
#include "especie.h"
#include "fisica.h"

namespace nebulosa {

// Lista de desenho montada a cada quadro (memória fixa, sem malloc).
class Cena {
public:
    static constexpr int MAX_PONTOS = 4096;
    static constexpr int MAX_CONTORNOS = 64;
    static constexpr int MAX_CAMINHOS = 64;
    static constexpr int MAX_FORMAS = 32;

    void limpar();
    // Caminho = um ou mais contornos. Pontos já em unidades do rosto (412).
    void ponto(float x, float y);
    void fechar_contorno(bool fechado);
    int fechar_caminho();  // devolve o número do caminho
    void preencher(int caminho, desenho::Cor cor, float alfa = 1.f, int recorte = -1);
    void tracar(int caminho, float largura, bool ponta_redonda, desenho::Cor cor, float alfa = 1.f,
                int recorte = -1);

    desenho::Lista lista() const { return {contornos_, caminhos_, formas_, n_formas_}; }
    bool estourou() const { return estourou_; }
    int n_pontos() const { return n_pontos_; }

    desenho::Cor fundo{0, 0, 0};

private:
    desenho::Ponto pontos_[MAX_PONTOS];
    desenho::Contorno contornos_[MAX_CONTORNOS];
    desenho::Caminho caminhos_[MAX_CAMINHOS];
    desenho::Forma formas_[MAX_FORMAS];
    int n_pontos_ = 0, n_contornos_ = 0, n_caminhos_ = 0, n_formas_ = 0;
    int inicio_contorno_ = 0, inicio_caminho_ = 0;
    bool estourou_ = false;
};

// Forma desenhada que está entrando ou saindo num lugar do rosto (morph do editor).
struct Morph {
    bool ativo = false;
    float w = 0.f;                       // 0 = desenho procedural, 1 = forma inteira
    const Forma* forma = nullptr;        // estilo, efeitos e gap vêm da forma alvo
    desenho::Ponto pts[PONTOS_FORMA];    // contorno do momento (vai virando o da forma alvo)
    desenho::Ponto pts_m[PONTOS_FORMA];
};

// Tudo que o rosto precisa para ser desenhado num instante.
struct EstadoRosto {
    float v[N_EIXOS];          // eixos do momento
    float t = 0.f;             // segundos (contorno do olho e efeitos)
    float piscada = 1.f;       // 1 aberto, ~0 fechado (bm do editor)
    float respiro = 0.f;       // sobe e desce do rosto (bob do editor)
    float extras[N_EXTRAS] = {0, 0, 1, 0, 1};  // x, y, escala, giro, força dos efeitos (já com exag)
    const Morph* morph[N_SLOTS] = {nullptr, nullptr, nullptr, nullptr};
    // Dança (só no toy, o editor não tem): desce e inclina o rosto todo, por fora do movimento
    // da pose. Não mexe no recorte das bochechas, então não custa a passada extra do recorte.
    float balanco_y = 0.f, balanco_giro = 0.f;
    // Física (olhos, boca, pupilas e bochechas soltos). nullptr = tudo no lugar, igual ao editor
    // sem física.
    const EstadoFisica* fisica = nullptr;
};

// Monta o rosto na cena (limpa a cena antes). O fundo vai em cena.fundo.
// O editor recorta as bochechas pelo círculo da tela. Com o rosto no lugar, a placa pula esse
// recorte (os cantos pretos já escondem o que sai do círculo, e o recorte custa uma passada
// a mais na tela toda); só muda a borda do círculo onde a bochecha encosta. `exato` = true
// recorta sempre, igual ao editor (o teste no PC usa, para comparar pixel a pixel).
void montar_rosto(Cena& cena, const Bichinho& b, const EstadoRosto& e, bool exato = false);

// Aplica uma pose ao rosto neutro (applyPose do editor). d pode ser nullptr.
void aplicar_pose(const float base[N_EIXOS], const float d[N_EIXOS], float exag, float saida[N_EIXOS]);

}  // namespace nebulosa
