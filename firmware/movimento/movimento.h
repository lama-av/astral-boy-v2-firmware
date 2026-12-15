// Movimento do bichinho (etapa 7): o acelerômetro (MPU6050) vira gestos e "física dos olhos".
// docs/ux/toy.md: "Física dos olhos; chacoalhar demais = tonto; de cabeça para baixo = estranha",
// "queda = assustado", "silencioso rápido: de cabeça para baixo por 2 s", "movimento contínuo de
// caminhada é ignorado".
//
//  - OLHAR: um tranco faz os olhos ficarem para trás e voltarem ao meio (~0,5 s). Inclinar faz os
//    olhos irem para o lado de baixo e FICAREM lá enquanto ele estiver inclinado.
//  - INCLINAÇÃO: quanto o "baixo" mudou em relação ao normal. Em pé, o normal é sempre em pé
//    (girar para o lado vale para sempre). Deitado, ele se acostuma devagar (~15 s) com a posição.
//  - CHACOALHANDO: vai e volta forte (3 viradas de sentido em 1 s). Enquanto chacoalha, as peças
//    do rosto se soltam (física). Inclinar, mesmo rápido, é para um lado só: não solta.
//  - SACUDIU: 3 trancos > 2,5 g além do peso em 1,5 s, cada um para o lado contrário do anterior.
//    Correr no bolso dá trancos sempre para o mesmo lado: não conta.
//  - CAIU: queda livre (quase sem peso) por 80 ms.
//  - BATIDA: um tranco curto e isolado (bater de leve no aparelho), com sossego antes e depois.
//  - VIROU: de cabeça para baixo (mais de 135 graus) por 1 s.
//  - LEVANTOU: estava abaixado (pendurado na mão, de lado ou de bruços) por 1 s e veio rápido para
//    a frente do rosto, onde parou: é para ver a hora. Pegar da mesa, com a tela para cima, não conta.
//  - TELA PARA BAIXO: deitado com o vidro na mesa, imóvel, por 2 s.
//
// Eixos da TELA: x para a direita, y para cima, z saindo da tela. Parado em pé, o sensor lê
// y = +1 g (a reação ao peso aponta para cima). Como o sensor está montado muda de placa para
// placa: `Eixos` diz qual eixo do sensor é cada eixo da tela (e o comando `calibrar` descobre).
//
// C++ puro, sem nada de placa: roda igual no PC (testes/pc/teste_movimento.cpp).
#pragma once
#include <cstdint>

namespace movimento {

struct Amostra {
    float ax, ay, az;  // aceleração em g
    float gx, gy, gz;  // giro em graus por segundo
};

enum class Gesto { Nada, Sacudiu, Caiu, Batida, Virou, Levantou };
const char* nome(Gesto g);

// Para cada eixo da tela (x, y, z): qual eixo do sensor (1, 2 ou 3) e o sinal. {1, 2, 3} = igual.
struct Eixos {
    int8_t e[3] = {1, 2, 3};
};
// Descobre os eixos com duas medidas paradas: em pé (tela de frente para você) e deitado (tela
// para cima). Devolve false se as medidas não fazem sentido (mexeu, ou os dois eixos são o mesmo).
bool calcular_eixos(const float em_pe[3], const float deitado[3], Eixos& saida);
// Aplica os eixos numa leitura crua do sensor.
Amostra na_tela(const Amostra& crua, const Eixos& eixos);

class Movimento {
public:
    using Aviso = void (*)(const char* texto);
    explicit Movimento(Aviso aviso = nullptr);

    // Uma leitura do sensor já nos eixos da tela (umas 100 por segundo). `agora` em segundos.
    Gesto amostra(const Amostra& a, double agora);

    // Para onde os olhos escorregam agora (-1 a 1; y positivo = para baixo, como no animador).
    float olhar_x() const { return olhar_x_; }
    float olhar_y() const { return olhar_y_; }
    float agitacao() const { return agitacao_; }  // tranco além do peso, suavizado (g)
    bool de_cabeca_para_baixo() const { return virado_; }
    bool tela_para_baixo() const { return bruco_; }
    bool chacoalhando() const { return chacoalhando_; }
    // Para a física do rosto (eixos da tela, em g): o peso (gravidade, suavizado) e a leitura
    // do momento (já sem leituras quebradas). Tranco = leitura - peso.
    const float* peso() const { return peso_; }
    const float* leitura() const { return leitura_; }
    // Inclinação em relação ao normal (eixos da tela, em g; x, y). A física usa para "pesar" os
    // olhos para o lado de baixo mesmo sem sacudir.
    const float* inclinacao() const { return inclina_; }

    // A cada 0,5 s, manda os números (para conferir os eixos e calibrar).
    bool falar_numeros = false;

    // Números das regras (públicos para o teste no PC).
    static constexpr float GANHO_OLHAR = 2.2f;      // 0,45 g de mudança = olhar todo para o lado
    static constexpr float TAU_RAPIDO = .06f;       // s
    static constexpr float TAU_PESO = .25f;         // s: estimativa do peso, para separar o tranco
    static constexpr float GANHO_INCLINA = 1.6f;    // olhar por g de inclinação (~40 graus = todo)
    static constexpr float TAU_NORMAL = 15.f;       // s: deitado, em quanto tempo acostuma
    static constexpr float EM_PE = .7f;             // g no plano da tela: está em pé
    static constexpr float MEXIDA = .35f;           // g além do peso: está mexendo
    static constexpr float CHACO_PICO = .55f;       // g além do peso, num eixo, para contar um "vai"
    static constexpr double CHACO_VOLTA = .35;      // s: o "volta" tem que vir até este tempo depois
    static constexpr int CHACO_VIRADAS = 3;         // vai, volta, vai, volta
    static constexpr double CHACO_JANELA = 1.0;     // s
    static constexpr float SACUDIR_PICO = 2.5f;     // g além do peso, num eixo
    static constexpr int SACUDIR_PICOS = 3;         // cada um com o sentido trocado
    static constexpr double SACUDIR_JANELA = 1.5;   // s
    static constexpr double SACUDIR_DESCANSO = 1;   // s: continuar sacudindo estica a tontura
    static constexpr float QUEDA_G = .35f;          // menos que isso de peso = caindo
    static constexpr double QUEDA_TEMPO = .08;      // s
    static constexpr double QUEDA_DESCANSO = 2;     // s
    static constexpr float BATIDA_PICO = .9f;       // g além do peso
    static constexpr double BATIDA_SOSSEGO = .25;   // s quieto antes
    static constexpr double BATIDA_CURTA = .12;     // s: a mexida inteira dura menos que isso
    static constexpr double BATIDA_CONFERE = .15;   // s quieto depois
    static constexpr float VIRADO_Y = -.71f;        // mais de 135 graus
    static constexpr double VIRADO_TEMPO = 1;       // s
    static constexpr float BRUCO_Z = -.8f;          // o vidro para baixo
    static constexpr float BRUCO_QUIETO = .04f;     // g: na mesa; na mão sempre treme mais
    static constexpr double BRUCO_TEMPO = 2;        // s

    static constexpr float ABAIXADO_Y = .2f;        // g: menos que isso no y = não está de frente para ninguém
    static constexpr float ABAIXADO_Z = .7f;        // g: mais que isso = deitado com a tela para cima
    static constexpr double ABAIXADO_TEMPO = 1;     // s
    static constexpr float OLHANDO_Y = .5f;         // g: de frente para o rosto, até uns 60 graus deitado
    static constexpr float OLHANDO_X = .5f;         // g: até 30 graus de lado
    static constexpr float OLHANDO_QUIETO = .25f;   // g de agitação
    static constexpr double OLHANDO_TEMPO = .2;     // s parado na frente do rosto
    static constexpr double LEVANTAR_TEMPO = 1.8;   // s de sair de baixo até parar

private:
    void avisar(const char* fmt, ...) const;

    Aviso aviso_;
    bool iniciado_ = false;
    float ultimas_[2][3] = {};  // duas leituras anteriores, para a mediana de 3
    double antes_ = 0;
    float rapido_[3] = {}, peso_[3] = {}, leitura_[3] = {};
    float normal_[2] = {0, 1}, inclina_[2] = {0, 0};
    float olhar_x_ = 0, olhar_y_ = 0, agitacao_ = 0;

    // chacoalhar: em cada eixo, o sentido e o instante do último "vai"; e as últimas viradas
    int sentido_[3] = {0, 0, 0};
    double sentido_em_[3] = {-1e9, -1e9, -1e9};
    double viradas_[CHACO_VIRADAS] = {-1e9, -1e9, -1e9};
    bool chacoalhando_ = false;
    // sacudir
    struct {
        double em[SACUDIR_PICOS] = {-1e9, -1e9, -1e9};
        int sentido = 0;
    } trancos_[3];  // um por eixo
    double ultimo_sacudir_ = -1e9;
    // queda
    double sem_peso_desde_ = -1;
    bool caiu_ = false;
    double ultima_queda_ = -1e9;
    // batida: cada "mexida" é um trecho com o tranco acima de MEXIDA
    bool mexendo_ = false;
    double mexida_inicio_ = 0, mexida_fim_ = -1e9, sossego_antes_ = 0;
    float mexida_pico_ = 0;
    double batida_em_ = -1;  // candidata esperando o sossego depois
    // virado
    double virado_desde_ = -1;
    bool virado_ = false;
    double bruco_desde_ = -1;
    bool bruco_ = false;
    double abaixado_desde_ = -1, abaixado_em_ = -1, olhando_desde_ = -1;
    double prox_numeros_ = 0;
};

}  // namespace movimento
