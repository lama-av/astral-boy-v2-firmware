// As telas do dono na v2.0 (docs/ux/toy.md): Rosto -> Constelação -> Astrolábio -> Cristais -> Eu -> Rosto, em carrossel.
// Pintor: desenha a Constelação, o card e o Eu. O Rosto continua sendo do animador.
// A navegação e o swipe estão em navegador.h.
// C++ puro: roda igual na placa e no PC.
#pragma once
#include <cstddef>
#include <cstdint>
#include <ctime>

#include "animador.h"
#include "colecao.h"
#include "cristais.h"
#include "jornada.h"
#include "navegador.h"
#include "papel.h"
#include "rosto.h"
#include "sorteio.h"

namespace telas {

// A vaga do n-ésimo bichinho da coleção (pulando as vazias), e o contrário; -1 = não tem.
int vaga_na_posicao(const colecao::Colecao& c, int posicao);
int posicao_da_vaga(const colecao::Colecao& c, int vaga);
// O que está em (x, y) no mapa: -1 = nada, 0 = o rosto do centro, 1 a 6 = o vizinho na direção n - 1.
int lugar_em(float x, float y);
// (x, y) está no "Usar rosto" do card?
bool no_usar_rosto(float x, float y);
// O que dá para mudar em Eu -> Ajustes, e em qual deles (x, y) está; N = nenhum.
enum class Ajuste : uint8_t { Silencioso, Volume, Toque, Encontros, N };
Ajuste ajuste_em(float x, float y);
// O que foi tocado na roda do Astrolábio: 0 = o escolhido (o do topo, ou o meio), 1 a 11 = a quantas
// casas do topo, no sentido horário; -1 = nada.
int casa_em(float x, float y);
inline constexpr int VOLUMES = 5, TOQUES = 3;

// O que a tela Eu mostra além do bichinho.
struct Sobre {
    const char* versao = "";
    int dias = -1;        // de calendário desde o nascimento; -1 = não se sabe
    int dias_vida = -1;   // dias inteiros de vida, para a fase e os marcos
    bool silencioso = false;
    bool encontros = true;
    int volume = 3;       // 1 a VOLUMES
    int toque = 1;        // 0 = leve, 1 = normal, 2 = firme
};

// O que foi tocado na tela dos cristais, com `n` na mão: 0 a n-1 = um da fileira; NO_CENTRO; -1 = nada.
inline constexpr int NO_CENTRO = 100;
int cristal_em(float x, float y, int n);

class Pintor {
public:
    // `reservar`: de onde vem a memória (na placa, a PSRAM). Use pronto() antes de desenhar.
    Pintor(const nebulosa::Pacote& pacote, int largura_tela, void* (*reservar)(size_t));
    bool pronto() const { return pronto_; }

    // O mapa visto pela câmera, com o rosto `foco` (o índice) no centro quando ela está parada.
    const Papel& constelacao(const colecao::Colecao* c, int foco, Navegador::Camera camera);
    // `data` = o dia em que nasceu ou se conheceram, já em texto; vazio = não se sabe.
    const Papel& card(const colecao::Colecao* c, int vaga, const char* data = "");
    // reg = o registro do bichinho da tela, se ele está guardado na coleção; senão, nullptr.
    const Papel& eu(const nebulosa::Nascido& n, const contratos::Registro* reg, Parte parte, const Sobre& sobre);
    // O mapa da jornada: um signo, ou a roda com os 12 (RODA). `ativo` = quem anda na trilha.
    // topo = o signo no topo da roda, com fração enquanto ela gira.
    const Papel& astrolabio(uint32_t passos, int signo, float topo, const contratos::Registro* ativo);
    // A tela Nebulosa. `t` = segundos, para o cristal cheio flutuar; `abrindo` >= 0 = está despertando.
    const Papel& cristais(const jornada::Cristais& c, uint32_t passos, double t, float abrindo = -1);
    // A hora e o dia, na cor do bichinho; nullptr = o toy não sabe a hora.
    const Papel& relogio(desenho::Cor fundo, const tm* d);
    // O rosto inteiro de um bichinho guardado, parado. nullptr se ele não nasce.
    const nebulosa::Cena* rosto_de(const contratos::Registro& r);
    // Cola os rostinhos da última constelacao() ou card() no quadro RGB565 já desenhado, só nas
    // linhas de y0 até y1 (os dois núcleos colam juntos, cada um nas suas faixas).
    void colar(uint16_t* quadro, int y0, int y1) const;
    void colar(uint16_t* quadro) const { colar(quadro, 0, w_); }

    // Cada rostinho custa dezenas de ms, então é feito um por vez, e os próximos antes de
    // aparecerem. antecipar() pede os que estão até `raio` casas do foco; preparar_um() faz um.
    void antecipar(const colecao::Colecao* c, int foco, int raio);
    enum class Feito : uint8_t { Nada, Escondido, AVista };
    Feito preparar_um();
    // Faz já o rostinho deste registro.
    void preparar(const contratos::Registro& r);

private:
    struct Miniatura {
        uint16_t* px = nullptr;
        int lado = 0;
        bool feita = false;
        // de quem é
        uint32_t dna = 0;
        uint8_t arquetipo = 0, linha = 0;
        bool cinza = false;
        int nivel = -1;
        uint32_t uso = 0;  // o menor é o que está há mais tempo sem aparecer
    };
    static constexpr int GUARDADAS = 24;  // os 7 da tela, o anel seguinte (12) e uma folga
    void dar_dono(Miniatura& m, const contratos::Registro& r);
    int pedir(const contratos::Registro& r);  // número da miniatura deste bichinho
    void fazer(Miniatura& m);

    const nebulosa::Pacote& pacote_;
    int w_;
    bool pronto_ = false;
    Papel* papel_ = nullptr;
    nebulosa::Nascido* nascido_ = nullptr;
    nebulosa::Cena* cena_ = nullptr;
    void* anim_ = nullptr;
    void* quadro_ = nullptr;
    Miniatura mini_[GUARDADAS], grande_;
    bool ver_grande_ = false;
    struct {
        int mini;
        float x, y, d;  // centro e diâmetro
    } postos_[GUARDADAS];
    int n_postos_ = 0;
    uint32_t relogio_ = 0;
};

}  // namespace telas
