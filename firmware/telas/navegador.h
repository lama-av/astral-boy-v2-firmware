// A navegação das telas do dono (docs/ux/toy.md). Toda troca é um swipe na direção do dedo:
// a tela atual sai e a outra entra colada nela (decisão do Raphael em 15/12/2026).
//   Gestos     o dedo no vidro vira carinho, toque rápido ou swipe
//   Navegador  em que lugar estamos, para onde o swipe leva e quanto já andou
//   deslizar   junta as "fotos" das duas telas num quadro
// C++ puro: roda igual na placa e no PC.
#pragma once
#include <cstdint>

namespace telas {

// O relógio não está no carrossel: desce da borda de cima, por cima do rosto.
enum class Tela : uint8_t { Rosto, Constelacao, Eu, Relogio, N };
inline constexpr int NO_CARROSSEL = 3;
enum class Parte : uint8_t { Dados, Diario, Dono, Ajustes, N };  // da tela Eu
const char* nome(Tela t);

// Para onde o dedo (e o desenho) anda.
enum class Dir : uint8_t { Nenhuma, Esquerda, Direita, Cima, Baixo };

// Um lugar da navegação: a tela e onde estamos dentro dela.
struct Lugar {
    Tela tela = Tela::Rosto;
    int pagina = 0;   // da Constelação
    int card = -1;    // vaga do card aberto; -1 = fechado
    int parte = 0;    // do Eu
    int rosto = -1;   // só no destino: a vaga do bichinho que vai virar o rosto
    bool operator==(const Lugar& o) const {
        return tela == o.tela && pagina == o.pagina && card == o.card && parte == o.parte && rosto == o.rosto;
    }
};

inline constexpr double VOLTA_AO_ROSTO = 8;  // segundos sem mexer
inline constexpr double RELOGIO_SOME = 3;

class Navegador {
public:
    // O que existe agora, para saber até onde dá para ir.
    struct Contexto {
        int paginas = 1;
        int proximo_rosto = -1;  // vaga do próximo bichinho seu; -1 = não tem outro
    };
    enum class Fim : uint8_t { Nada, Chegou, Voltou };

    const Lugar& lugar() const { return atual_; }
    bool em_troca() const { return dir_ != Dir::Nenhuma; }
    Dir dir() const { return dir_; }
    const Lugar& destino() const { return destino_; }
    bool tem_destino() const { return tem_destino_; }  // false = fim da linha: só estica e volta
    // Esta troca é do relógio: ele anda e a outra tela fica parada embaixo.
    bool por_cima() const { return atual_.tela == Tela::Relogio || destino_.tela == Tela::Relogio; }
    float avanco(double agora) const;                  // 0 = ainda na atual, 1 = na outra

    // Swipe com o dedo: começar, arrastar (fração da tela) e soltar (frações por segundo).
    // começar = false se esse gesto não faz nada aqui.
    bool comecar(Dir d, const Contexto& c, double agora);
    void arrastar(float fracao, double agora);
    void soltar(float velocidade, double agora);

    // O mesmo, sem dedo: a troca anda sozinha.
    bool passar(Dir d, const Contexto& c, double agora);
    void ir(Tela t, double agora);  // pelo lado mais curto
    void abrir_card(int vaga, double agora);
    void fechar_card(double agora);

    void mexeu(double agora) { ultimo_ = agora; }
    void segurar(bool s) { presa_ = s; }  // teste: não volta sozinha ao rosto
    bool presa() const { return presa_; }
    // Chamar todo quadro. Chegou: lugar() já é o novo, e destino() ainda diz qual era o pedido.
    Fim passo(double agora);

private:
    void sozinho(const Lugar& para, Dir d, double agora);

    Lugar atual_, destino_;
    Dir dir_ = Dir::Nenhuma;
    bool tem_destino_ = false, dedo_ = false, presa_ = false;
    float de_ = 0, ate_ = 0;
    double inicio_ = 0, dura_ = 0, ultimo_ = 0;
};

// Gesto de borda: começa a menos de FAIXA_BORDA_PX do vidro e entra na tela. 55 (a faixa aceita no
// handoff é 25 a 60): o toque é lido a cada ~35 ms e, num swipe rápido, o primeiro ponto já vem de dentro.
inline constexpr float FAIXA_BORDA_PX = 55;

class Gestos {
public:
    enum class Tipo : uint8_t { Nada, Comecou, Arrastou, Soltou, Tocou };
    struct Saida {
        Tipo tipo = Tipo::Nada;
        Dir dir = Dir::Nenhuma;  // Comecou
        float valor = 0;         // Arrastou: fração da tela; Soltou: frações por segundo
        float x = 0, y = 0;      // Tocou
        bool carinho = false;    // o dedo está no bichinho (vai para o Comportamento)
    };
    // x e y em unidades da tela de 412. No rosto, só vale swipe que começa na borda; nas outras
    // telas vale em qualquer lugar. `ocupado`: uma troca ainda está andando (dedo novo é ignorado).
    Saida passo(bool encostou, float x, float y, double agora, bool no_rosto, bool ocupado);

private:
    enum class Fase : uint8_t { Solto, Espera, Carinho, Arraste, Ignora } fase_ = Fase::Solto;
    float x0_ = 0, y0_ = 0, x_ = 0, y_ = 0, andou_ = 0, vel_ = 0;
    double t0_ = 0, antes_ = 0, visto_ = -9;
    Dir dir_ = Dir::Nenhuma;
};

// `a` sai e `b` entra, na direção `d`. b = nullptr: preto. Quadros de w x w.
// por_cima: só uma anda. Para baixo, `b` desce cobrindo `a`; para cima, `a` sobe descobrindo `b`.
void deslizar(uint16_t* para, const uint16_t* a, const uint16_t* b, int w, Dir d, float avanco, bool por_cima = false);

}  // namespace telas
