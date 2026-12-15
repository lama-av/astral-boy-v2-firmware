// As telas do dono na v2.0 (docs/ux/toy.md): Rosto -> Constelação -> Eu -> Rosto, em carrossel.
// Pintor: desenha a Constelação, o card e o Eu. O Rosto continua sendo do animador.
// A navegação e o swipe estão em navegador.h.
// C++ puro: roda igual na placa e no PC.
#pragma once
#include <cstddef>
#include <cstdint>

#include "animador.h"
#include "colecao.h"
#include "navegador.h"
#include "papel.h"
#include "rosto.h"
#include "sorteio.h"

namespace telas {

inline constexpr int POR_PAGINA = 7;  // rostinhos por página da Constelação

int paginas(int quantos);
// A vaga do n-ésimo bichinho da coleção (pulando as vazias); -1 = não tem.
int vaga_na_posicao(const colecao::Colecao& c, int posicao);
// Qual dos 7 lugares da página está em (x, y), de 0 a 6; -1 = nenhum.
int lugar_em(float x, float y);
// (x, y) está no "Usar rosto" do card?
bool no_usar_rosto(float x, float y);

class Pintor {
public:
    // `reservar`: de onde vem a memória (na placa, a PSRAM). Use pronto() antes de desenhar.
    Pintor(const nebulosa::Pacote& pacote, int largura_tela, void* (*reservar)(size_t));
    bool pronto() const { return pronto_; }

    const Papel& constelacao(const colecao::Colecao* c, int pagina, int card);
    // reg = o registro do bichinho da tela, se ele está guardado na coleção; senão, nullptr.
    const Papel& eu(const nebulosa::Nascido& n, const contratos::Registro* reg, Parte parte, const char* versao,
                    int dias = -1);  // dias de vida; -1 = não se sabe
    // A hora, na cor do bichinho; h < 0 = o toy não sabe a hora.
    const Papel& relogio(desenho::Cor fundo, int h, int m);
    // O rosto inteiro de um bichinho guardado, parado. nullptr se ele não nasce.
    const nebulosa::Cena* rosto_de(const contratos::Registro& r);
    // Cola os rostinhos da última constelacao() no quadro RGB565 já desenhado.
    void colar(uint16_t* quadro) const;

    // Cada rostinho custa ~35 ms, então é feito um por vez, e os das páginas vizinhas antes de
    // aparecerem. antecipar() pede os de uma página; preparar_um() faz um dos que faltam.
    void antecipar(const colecao::Colecao* c, int pagina);
    enum class Feito : uint8_t { Nada, Escondido, AVista };
    Feito preparar_um();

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
    static constexpr int GUARDADAS = 3 * POR_PAGINA;  // esta página e as duas vizinhas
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
        float x, y;
    } postos_[POR_PAGINA];
    int n_postos_ = 0;
    uint32_t relogio_ = 0;
};

}  // namespace telas
