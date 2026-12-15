// As telas do dono na v2.0 (docs/ux/toy.md): Rosto -> Constelação -> Eu -> Rosto, em carrossel.
// Navegador: em que tela estamos e a troca (a atual encolhe até um pontinho, a outra cresce).
// Pintor: desenha a Constelação, o card e o Eu. O Rosto continua sendo do animador.
// C++ puro: roda igual na placa e no PC.
#pragma once
#include <cstddef>
#include <cstdint>

#include "animador.h"
#include "colecao.h"
#include "papel.h"
#include "rosto.h"
#include "sorteio.h"

namespace telas {

enum class Tela : uint8_t { Rosto, Constelacao, Eu, N };
enum class Parte : uint8_t { Dados, Diario, Dono, Ajustes, N };  // da tela Eu
const char* nome(Tela t);

inline constexpr int POR_PAGINA = 7;         // rostinhos por página da Constelação
inline constexpr double VOLTA_AO_ROSTO = 8;  // segundos sem mexer

class Navegador {
public:
    Tela tela() const { return tela_; }  // a que está na tela agora
    float zoom(double agora) const;      // 1 = inteira; perto de 0 = um pontinho
    void ir(Tela t, double agora);
    void lado(int passo, double agora);  // +1 = próxima, -1 = anterior; dá a volta
    // Na Constelação troca de página; no Eu, de parte. Sem dar a volta.
    void rolar(int passo, int total, double agora);
    void abrir_card(int vaga, double agora);
    void fechar_card(double agora);
    void mexeu(double agora) { ultimo_ = agora; }
    void segurar(bool s) { presa_ = s; }  // teste: não volta sozinha ao rosto
    bool presa() const { return presa_; }
    void passo(double agora);

    int pagina() const { return pagina_; }
    int card() const { return card_; }  // vaga do card aberto; -1 = fechado
    Parte parte() const { return Parte(parte_); }

private:
    Tela tela_ = Tela::Rosto, destino_ = Tela::Rosto;
    double inicio_ = -9, ultimo_ = 0;
    bool presa_ = false;
    int pagina_ = 0, parte_ = 0, card_ = -1;
};

int paginas(int quantos);
// A vaga do n-ésimo bichinho da coleção (pulando as vazias); -1 = não tem.
int vaga_na_posicao(const colecao::Colecao& c, int posicao);

class Pintor {
public:
    // `reservar`: de onde vem a memória (na placa, a PSRAM). Use pronto() antes de desenhar.
    Pintor(const nebulosa::Pacote& pacote, int largura_tela, void* (*reservar)(size_t));
    bool pronto() const { return pronto_; }

    // O rosto do animador encolhido, para a troca de tela.
    const Papel& rosto(const nebulosa::Cena& cena, float zoom);
    const Papel& constelacao(const colecao::Colecao* c, int pagina, int card, float zoom);
    // reg = o registro do bichinho da tela, se ele está guardado na coleção; senão, nullptr.
    const Papel& eu(const nebulosa::Nascido& n, const contratos::Registro* reg, Parte parte, const char* versao,
                    float zoom);
    // Cola os rostinhos da última constelacao() no quadro RGB565 já desenhado.
    void colar(uint16_t* quadro) const;
    // Faz no máximo um rostinho que falta (um por quadro, para não travar). true = fez.
    bool preparar_um();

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
        // onde vai, na tela de 412 (d = diâmetro; 0: não aparece agora)
        float x = 0, y = 0, d = 0;
    };
    void esconder();
    void pedir(Miniatura& m, const contratos::Registro& r, float x, float y, float d, float zoom);

    const nebulosa::Pacote& pacote_;
    int w_;
    bool pronto_ = false;
    Papel* papel_ = nullptr;
    nebulosa::Nascido* nascido_ = nullptr;
    nebulosa::Cena* cena_ = nullptr;
    void* anim_ = nullptr;
    void* quadro_ = nullptr;
    Miniatura mini_[POR_PAGINA], grande_;
};

}  // namespace telas
