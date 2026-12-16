// A brincadeira (docs/ux/toy.md): dois toys muito perto brincam juntos por uns segundos, e o rosto do
// amigo entra pela borda. Aqui ficam a combinação entre os dois e a coreografia; o rádio e o desenho
// ficam em main. C++ puro.
//
// O aparelho de menor id conduz: escolhe a brincadeira e marca o tempo, e o outro segue o relógio dele.
// O rádio não diz de que lado o outro está: quem conduz vê o amigo à direita, e o outro, à esquerda.
#pragma once
#include "encontros.h"

namespace encontros {

enum class Jogo : uint8_t { PegaPega, Espelho, Danca, Troca, N };
const char* nome(Jogo j);

// O que os dois dizem um ao outro enquanto brincam (formato provisório, como o cartão).
struct Recado {
    enum Tipo : uint8_t { Brincar, Tchau, Pedido } tipo = Brincar;
    Jogo jogo = Jogo::PegaPega;
    uint16_t ms = 0;    // tempo da brincadeira; 0 = ainda chamando
    uint32_t para = 0;  // id do aparelho
};
// "AB+", versão 1, tipo, jogo, ms, para.
inline constexpr size_t TAM_RECADO = 12;
void escrever(const Recado& r, uint8_t bytes[TAM_RECADO]);
bool ler(const uint8_t* bytes, size_t n, Recado& r);

class Brincadeira {
public:
    // Sinal em dBm, medido com a Waveshare e a dev240 lado a lado: -26 a -32.
    static constexpr float PERTO = -38, LONGE = -50;
    static constexpr double DURA = 15, SAI = .8;
    static constexpr double DESCANSO = 300;  // continuam juntos: brincam de novo depois disto

    enum class Fase : uint8_t { Livre, Chamando, Brincando, Saindo, Cansado };

    void iniciar(uint32_t eu, uint32_t semente) { eu_ = eu, sorteio_ = semente | 1; }
    void ouviu(uint32_t origem, const Cartao& c, int sinal, double agora);
    void recado(const Recado& r, uint32_t origem, int sinal, double agora);
    // `pode` = acordado, no rosto e sem nada acontecendo.
    void passo(bool pode, double agora);
    // O que mandar agora, se for hora.
    bool mandar(Recado& r, double agora);
    // Brincar já, sem esperar o descanso (vale nos dois aparelhos).
    void pedir(Jogo j, double agora);

    Fase fase() const { return fase_; }
    bool na_tela() const { return fase_ == Fase::Brincando || fase_ == Fase::Saindo; }
    Jogo jogo() const { return jogo_; }
    bool conduz() const { return eu_ < amigo_.origem; }
    double tempo(double agora) const { return agora - inicio_; }
    double saindo_ha(double agora) const { return fase_ == Fase::Saindo ? agora - mudou_ : -1; }
    bool foi_ate_o_fim() const { return ate_o_fim_; }
    const Cartao& cartao() const { return amigo_.cartao; }
    uint32_t origem() const { return amigo_.origem; }
    float sinal() const { return amigo_.sinal; }
    // Há alguém por perto? Então vale mandar o cartão mais vezes.
    bool alguem_perto(double agora) const { return amigo_.vezes && agora - amigo_.em < 6 && amigo_.sinal > LONGE; }

private:
    void ir(Fase f, double agora) { fase_ = f, mudou_ = agora; }
    void mediu(int sinal, double agora);
    bool encostado(double agora) const { return amigo_.vezes >= 3 && amigo_.sinal >= PERTO && agora - amigo_.em < 3; }

    uint32_t eu_ = 0, sorteio_ = 1;
    struct {
        uint32_t origem = 0;
        Cartao cartao;
        float sinal = -100;
        int vezes = 0;
        double em = -100, recado_em = -100;
    } amigo_;
    Fase fase_ = Fase::Livre;
    Jogo jogo_ = Jogo::PegaPega;
    int forcado_ = -1, pedidos_ = 0;
    double mudou_ = -100, inicio_ = 0, prox_envio_ = 0, pausa_ate_ = 0;
    bool ate_o_fim_ = false;
};

// Um instante da brincadeira, visto por um dos dois. Medidas em 412.
struct Instante {
    struct Ator {
        const char* pose;
        float ox, oy;  // para onde olha
        bool danca;
    } eu, amigo;
    bool amigo_no_fundo;  // trocaram de lugar: quem está na bolha sou eu
    float x, y, d;        // a bolha: centro e diâmetro
};
// `saindo` = há quanto tempo está saindo; -1 = não está.
Instante instante(Jogo j, double t, bool conduz, double saindo);

}  // namespace encontros
