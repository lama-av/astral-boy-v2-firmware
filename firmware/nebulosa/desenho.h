// Desenhador da Nebulosa na placa: polígonos preenchidos, traços, transparência e recorte,
// todos com borda lisa. Não conhece a tela nem o chip: desenha num quadro RGB na memória,
// e a placa converte e envia. Por isso o mesmo código roda no PC (testes/pc) e na placa.
//
// Como a borda fica lisa: cada pixel recebe a fração exata da sua área coberta pela forma
// (cobertura analítica, sem sub-amostras), a mesma ideia que os navegadores usam.
#pragma once
#include <cstddef>
#include <cstdint>
#include <vector>

namespace desenho {

struct Ponto {
    float x, y;
};

struct Cor {
    uint8_t r, g, b;
};

// Uma linha de pontos. Ao preencher, todo contorno é fechado. No traço, só se fechado = true.
struct Contorno {
    const Ponto* pontos;
    int n;
    bool fechado;
};

class Cantos;

class Quadro {
public:
    // Memória que o quadro precisa (cores + rascunho da cobertura + máscara do recorte).
    static size_t bytes_necessarios(int largura, int altura);

    // `memoria` precisa ter bytes_necessarios() e ficar viva enquanto o quadro existir.
    Quadro(int largura, int altura, void* memoria);

    int largura() const { return w_; }
    int altura() const { return h_; }

    // Unidades dos pontos -> pixels. O editor desenha num quadrado de 412: escala = largura / 412.
    void definir_escala(float s) { escala_ = s; }

    // Faixa: este quadro é só um pedaço da tela, das linhas y0 até y0 + altura().
    // `altura_tela` é a altura da tela inteira (para os cantos redondos). Sem chamar, a faixa
    // é a tela toda.
    void definir_faixa(int y0, int altura_tela) {
        oy_ = y0;
        altura_tela_ = altura_tela;
    }

    void limpar(Cor cor);

    // Preenche a forma (regra nonzero, como o canvas do navegador).
    void preencher(const Contorno* contornos, int n, Cor cor, float alfa = 1.f);

    // Traço com cantos redondos. Pontas redondas ou retas (como lineCap 'round' ou 'butt').
    // `largura` em unidades, como os pontos.
    void tracar(const Contorno* contornos, int n, float largura, bool ponta_redonda, Cor cor,
                float alfa = 1.f);

    // Recorte: a partir daqui, só aparece o que estiver dentro desta forma. Chamar de novo
    // recorta mais (fica só o que está dentro de todas). sem_recorte() volta ao normal.
    void recortar(const Contorno* contornos, int n);
    void sem_recorte();

    // Pinta de preto o que fica fora do círculo do tamanho da tela (a tela redonda simulada).
    void cantos_redondos();
    // O mesmo, com os cantos já calculados (bem mais rápido, para todo quadro).
    void cantos_redondos(const Cantos& cantos);

    // Converte para RGB565 com os dois bytes trocados (a ordem que a tela ST7789 recebe).
    void para_rgb565(uint16_t* destino) const;

    const uint8_t* rgb() const { return rgb_; }

private:
    struct Regiao {
        int x0, y0, x1, y1;
        bool vazia() const { return x1 <= x0 || y1 <= y0; }
    };

    Regiao regiao_dos(const Contorno* contornos, int n, float folga) const;
    Regiao limitar(Regiao r) const;
    void comecar(Regiao r);
    void aresta(float ax, float ay, float bx, float by);  // em pixels
    void linha(float x0, float y0, float x1, float y1);   // em pixels da região, x já dentro
    void poligono_px(const Ponto* p, int n);              // sempre no mesmo sentido
    // acumulada: o rascunho tem áreas a somar na linha (preencher); senão, já é a cobertura (traço).
    void pintar(Cor cor, float alfa, bool acumulada);

    int w_, h_;
    float escala_ = 1.f;
    int oy_ = 0;              // primeira linha da faixa, na tela
    int altura_tela_ = -1;    // -1: igual à altura do quadro
    uint8_t* rgb_;       // w * h * 3
    float* acc_;         // (w + 2) * h: rascunho da cobertura
    uint8_t* mascara_;   // w * h: recorte, 0 a 255
    bool recorte_ativo_ = false;
    Regiao rec_ = {0, 0, 0, 0};  // fora desta região, o recorte esconde tudo
    Regiao reg_ = {0, 0, 0, 0};  // região da forma sendo desenhada
};

// ---- Lista de formas (o formato que a ferramenta rosto-teste gera) ----

// Cantos pretos da tela redonda simulada, calculados uma vez (com o próprio cantos_redondos(),
// linha por linha). Guarda só os pixels de fora e da borda do círculo.
class Cantos {
public:
    Cantos(int largura, int altura_tela);

private:
    friend class Quadro;
    int w_, h_;
    std::vector<uint16_t> esq_, dir_;  // por linha: pixels [0, esq) e [dir, w) levam preto
    std::vector<uint32_t> inicio_;     // onde começa cada linha em alfa_
    std::vector<uint8_t> alfa_;        // quanto de preto (0 a 255), esquerda e depois direita
};

struct Caminho {
    uint16_t contorno, n;  // índice em Lista::contornos e quantos
};

enum class Tipo : uint8_t { Preencher, Traco };

struct Forma {
    Tipo tipo;
    uint16_t caminho;
    Cor cor;
    float alfa;
    float largura;       // só traço, em unidades
    bool ponta_redonda;  // só traço
    uint8_t n_recortes;
    int16_t recortes[2];  // caminhos que recortam esta forma (todos ao mesmo tempo)
};

struct Lista {
    const Contorno* contornos;
    const Caminho* caminhos;
    const Forma* formas;
    int n_formas;
};

// Desenha a lista inteira, na ordem, no quadro.
void desenhar_lista(Quadro& q, const Lista& lista);

}  // namespace desenho
