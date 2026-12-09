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

}  // namespace placa
