// Interface da placa: o resto do firmware só conhece estas funções.
// Cada placa (dev240 agora, ws146c depois) implementa este arquivo na sua pasta.
#pragma once
#include <cstdint>

namespace placa {

// Tamanho da tela em pixels (dev240: 240 x 240).
int largura();
int altura();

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

// Botão BOOT: true enquanto está apertado.
bool botao_boot();

// Sensor de toque (TTP223): true enquanto alguém encosta.
bool toque();

// Lê o que chegou pelo monitor serial (entrada COM ou USB nativa), sem esperar.
// Devolve quantos bytes foram escritos em `destino` (0 se não chegou nada).
int ler_serial(char* destino, int max);

}  // namespace placa
