// A navegação das telas do dono (docs/ux/toy.md). Toda troca é um swipe na direção do dedo:
// a tela atual sai e a outra entra colada nela (decisão do Raphael em 15/12/2026).
//   Gestos     o dedo no vidro vira carinho, toque rápido ou swipe
//   Navegador  em que lugar estamos, para onde o swipe leva e quanto já andou
//   deslizar   junta as "fotos" das duas telas num quadro
// C++ puro: roda igual na placa e no PC.
#pragma once
#include <cstdint>

#include "mapa.h"

namespace telas {

// O relógio não está no carrossel: desce da borda de cima, por cima do rosto.
// Astrolabio = o mapa da jornada de passos. Cristais = a tela Nebulosa.
enum class Tela : uint8_t { Rosto, Constelacao, Astrolabio, Cristais, Eu, Relogio, N };
inline constexpr int NO_CARROSSEL = 5;
inline constexpr int RODA = 12;  // no lugar do signo: a roda com os 12
enum class Parte : uint8_t { Dados, Diario, Dono, Ajustes, N };  // da tela Eu
const char* nome(Tela t);

// Para onde o dedo (e o desenho) anda.
enum class Dir : uint8_t { Nenhuma, Esquerda, Direita, Cima, Baixo };

// Um lugar da navegação: a tela e onde estamos dentro dela.
struct Lugar {
    Tela tela = Tela::Rosto;
    int foco = 0;     // na Constelação: o índice do rosto no centro da câmera; na roda: o signo no topo
    int card = -1;    // vaga do card aberto; -1 = fechado
    int parte = 0;    // do Eu
    int signo = 0;    // do Astrolábio: 0 a 11, ou RODA
    int rosto = -1;   // só no destino: a vaga do bichinho que vai virar o rosto
    bool operator==(const Lugar& o) const {
        return tela == o.tela && foco == o.foco && card == o.card && parte == o.parte && signo == o.signo && rosto == o.rosto;
    }
};

inline constexpr double VOLTA_AO_ROSTO = 8;  // segundos sem mexer
inline constexpr double RELOGIO_SOME = 5;  // decisão do Raphael em 15/12/2026 (era 3)

class Navegador {
public:
    // O que existe agora, para saber até onde dá para ir.
    struct Contexto {
        int quantos = 0;         // rostos na Constelação
        int foco = 0;            // o índice do rosto ativo: a câmera começa nele
        int proximo_rosto = -1;  // vaga do próximo bichinho seu; -1 = não tem outro
        int signo = 0;           // onde a jornada está: o Astrolábio abre nele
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
    void ir(Tela t, double agora, int foco = 0);  // pelo lado mais curto; foco: da Constelação, ou o signo
    void abrir_card(int vaga, double agora);
    void fechar_card(double agora);
    void pular(const Lugar& l, double agora);  // sem andar: quem chama cuida da passagem
    void abrir_signo(int signo, double agora);  // RODA = afasta

    // A roda dos signos é uma roleta: gira com o dedo e para com um signo no topo, que é o escolhido.
    // Em casas: 1 = um signo, no sentido horário.
    void girar(float casas, double agora);
    void largar(float casas_por_segundo, double agora);
    void girar_ate(int signo, double agora);
    void negar(double agora);  // um tranquinho: o escolhido está bloqueado
    float roda(double agora) const;  // o signo que está no topo, com fração no meio do caminho
    bool roda_andando(double agora) const { return !roda_dedo_ && agora - roda_inicio_ < roda_dura_; }

    // A câmera da Constelação vai para o vizinho nessa direção (mapa.h). Sem vizinho, dá uma puxadinha.
    void mover(int direcao, int quantos, double agora);
    struct Camera {
        float q = 0, r = 0;
    };
    Camera camera(double agora) const;
    bool camera_andando(double agora) const { return agora - cam_inicio_ < cam_dura_; }

    void mexeu(double agora) { ultimo_ = agora; }
    void segurar(bool s) { presa_ = s; }  // teste: não volta sozinha ao rosto
    bool presa() const { return presa_; }
    // Chamar todo quadro. Chegou: lugar() já é o novo, e destino() ainda diz qual era o pedido.
    Fim passo(double agora);

private:
    void rolar(float ate, double agora);
    void sozinho(const Lugar& para, Dir d, double agora);

    Lugar atual_, destino_;
    Dir dir_ = Dir::Nenhuma;
    bool tem_destino_ = false, dedo_ = false, presa_ = false;
    float de_ = 0, ate_ = 0;
    double inicio_ = 0, dura_ = 0, ultimo_ = 0;
    Camera cam_de_;
    int cam_puxa_ = -1;  // a direção sem vizinho
    double cam_inicio_ = 0, cam_dura_ = 0;
    float roda_de_ = 0, roda_ate_ = 0;
    double roda_inicio_ = 0, roda_dura_ = 0;
    bool roda_dedo_ = false;
};

// Gesto de borda: começa a menos de FAIXA_BORDA_PX do vidro e entra na tela. 55 (a faixa aceita no
// handoff é 25 a 60): o toque é lido a cada ~35 ms e, num swipe rápido, o primeiro ponto já vem de dentro.
inline constexpr float FAIXA_BORDA_PX = 55;

class Gestos {
public:
    enum class Tipo : uint8_t { Nada, Comecou, Arrastou, Soltou, Tocou, Apontou, Girou, Largou };
    // Rosto: só vale swipe que começa na borda. Livre: de qualquer lugar. Mapa (Constelação): da
    // borda lateral troca de tela; o resto arrasta o mapa: a câmera vai para o lado contrário ao do
    // dedo, como um mapa no celular (decisão do Raphael em 15/12/2026).
    // Roda: da borda lateral troca de tela; o resto gira a roleta em volta do centro.
    enum class Modo : uint8_t { Rosto, Livre, Mapa, Roda };
    struct Saida {
        Tipo tipo = Tipo::Nada;
        Dir dir = Dir::Nenhuma;  // Comecou
        float valor = 0;         // Arrastou: fração da tela; Soltou: frações por segundo;
                                 // Girou: casas; Largou: casas por segundo (horário = positivo)
        float x = 0, y = 0;      // Tocou
        int vizinho = 0;         // Apontou: a direção (mapa.h)
        bool carinho = false;    // o dedo está no bichinho (vai para o Comportamento)
    };
    // x e y em unidades da tela de 412. `ocupado`: uma troca ainda está andando (dedo novo é ignorado).
    Saida passo(bool encostou, float x, float y, double agora, Modo modo, bool ocupado);

private:
    enum class Fase : uint8_t { Solto, Espera, Carinho, Arraste, Gira, Ignora } fase_ = Fase::Solto;
    float x0_ = 0, y0_ = 0, x_ = 0, y_ = 0, andou_ = 0, vel_ = 0, gx_ = 0, gy_ = 0;
    double t0_ = 0, antes_ = 0, visto_ = -9;
    Dir dir_ = Dir::Nenhuma;
};

// `a` sai e `b` entra, na direção `d`. b = nullptr: preto. Quadros de w x w.
// por_cima: só uma anda. Para baixo, `b` desce cobrindo `a`; para cima, `a` sobe descobrindo `b`.
void deslizar(uint16_t* para, const uint16_t* a, const uint16_t* b, int w, Dir d, float avanco, bool por_cima = false);

// Gira a foto `de` em torno do centro (radianos, sentido horário) nas linhas y0 a y1 de `para`.
void girar(uint16_t* para, const uint16_t* de, int w, float angulo, int y0, int y1);

}  // namespace telas
