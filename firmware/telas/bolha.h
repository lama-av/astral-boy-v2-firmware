// A bolha com o rosto do amigo, colada sobre o quadro pronto na brincadeira.
#pragma once
#include <cstdint>

namespace telas {

// `rosto`: lado x lado, RGB565 com os bytes trocados. (x, y) = o centro, em pixels do quadro w x w.
// Só o que cai dentro da tela é colado. `aro` = a largura da borda branca.
void bolha(uint16_t* quadro, int w, const uint16_t* rosto, int lado, int x, int y, float aro);

}  // namespace telas
