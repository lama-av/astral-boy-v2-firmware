// Interface da placa: o resto do firmware só conhece estas funções.
// Cada placa implementa este arquivo na sua pasta. Esta é a cópia da Waveshare 1.46C (ws146c);
// as funções são as mesmas da dev240, só os números da placa mudam.
#pragma once
#include <cstdint>

namespace placa {

// Tamanho da tela em pixels (ws146c: 412 x 412, redonda).
int largura();
int altura();
// O vidro já é redondo: os cantos do quadro não aparecem, então não precisam ser pintados de preto.
constexpr bool VIDRO_REDONDO = true;

// Liga a tela e a luz de fundo. Chamar uma vez no começo.
void iniciar();

// Envia um quadro inteiro (cores RGB565, já na ordem de bytes da tela)
// e espera terminar.
void enviar_quadro(const uint16_t* pixels);

// Envia as linhas y0 até y0 + altura e volta sem esperar (o envio segue por DMA enquanto o
// programa desenha a próxima faixa). Antes de começar, espera a faixa anterior terminar.
// Os pixels precisam ficar intactos até a próxima chamada ou até esperar_envio().
void enviar_faixa(int y0, int altura, const uint16_t* pixels);
void esperar_envio();

// Empurra a imagem alguns pixels (contra marca no vidro). Vale a partir do próximo quadro inteiro.
void deslocar(int dx, int dy);

// O shield opcional, procurado uma vez ao ligar. Cada peça vale sozinha.
struct Shield {
    bool luz = false;    // VCNL4040: luz e proximidade
    bool vibra = false;  // DRV2605L: vibração
    bool algum() const { return luz || vibra; }  // o LED não responde: só existe junto com um deles
};
const Shield& shield();
// Todos os endereços que respondem no I2C da placa, em texto.
void listar_i2c(char* texto, int max);

// Tensão da bateria em volts; 0 = esta placa não mede. No USB, é a tensão de carga, não a da bateria.
float bateria_volts();
// Ligado a um computador. Um carregador de parede não aparece aqui.
bool no_computador();

// Sono leve: o programa para e continua daqui. Volta depois de `max_s`, num botão ou, se
// `com_toque`, num dedo na tela. true = alguém acordou. A tela precisa estar preta e sem luz.
bool cochilar(int max_s, bool com_toque);
const char* ultimo_cochilo();  // quanto dormiu e quem acordou, em texto
// Sono profundo: reinicia ao acordar, depois de `segundos` ou no PWR, se a placa tiver. O toque não
// acorda. Com 0, acorda a cada CONFERE_S só para ver a bateria: so_conferindo() = foi isso.
[[noreturn]] void dormir(int segundos);
bool so_conferindo();  // pode ser chamada antes de iniciar(), como bateria_volts() e dormir()
bool acordou_do_sono();
// Chamada logo antes de o botão PWR cortar a energia.
void ao_desligar(void (*avisar)());

// Luz de fundo da tela.
void luz(bool acesa);

// Botão BOOT: true enquanto está apertado.
bool botao_boot();

// Toque: true enquanto alguém encosta, e onde, em pixels da tela. Na ws146c vem do touch da tela
// (SPD2010).
bool toque(int& x, int& y);

// ---- Som (etapa 5) ----
// Microfone: 16 000 amostras por segundo, mono. O som só é lido para medir volume e batida,
// na hora; nunca é gravado nem enviado.
constexpr int TAXA_MICROFONE = 16000;
// Lê `n` amostras do microfone, esperando elas chegarem. Devolve quantas leu.
int ler_microfone(int16_t* destino, int n);

// Alto-falante: 24 000 amostras por segundo, mono.
constexpr int TAXA_ALTO_FALANTE = 24000;
// Toca `n` amostras. Liga o alto-falante se estiver desligado e espera ter lugar na fila
// (é isso que dá o ritmo).
void tocar(const int16_t* amostras, int n);
// Desliga o alto-falante depois do último som (como a v1): sem relógio, o amplificador se
// desliga e não chia, e o relógio parado não atrapalha o microfone.
void parar_som();

// ---- Movimento (etapa 7) ----
// Acelerômetro e giroscópio. Liga o sensor; false se ele não respondeu.
bool iniciar_movimento();
// Uma leitura, nos eixos do próprio sensor: aceleração em g, giro em graus por segundo.
bool ler_movimento(float acel[3], float giro[3]);
// Passos contados pelo próprio sensor desde que ligou, até com o chip em sono leve. false = este não conta.
bool ler_passos(uint32_t& total);
// Como o sensor está montado (QMI8658 na ws146c). Ainda não medido: o comando `calibrar` mostra
// a linha certa quando o sensor for ligado.
constexpr int8_t EIXOS_MOVIMENTO[3] = {2, 1, -3};  // medido em 11/12/2026: em pé +x, tela para cima -z

// ---- Hora ----
// Relógio da placa, em segundos Unix UTC. ler_hora = false: não tem relógio ou ele perdeu a hora.
bool ler_hora(uint32_t& utc);
bool acertar_hora(uint32_t utc);

// Lê o que chegou pelo monitor serial (entrada COM ou USB nativa), sem esperar.
// Devolve quantos bytes foram escritos em `destino` (0 se não chegou nada).
int ler_serial(char* destino, int max);

}  // namespace placa
