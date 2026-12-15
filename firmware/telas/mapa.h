// O mapa da Constelação: uma colmeia em espiral (handoff-ux-1512-camera.md). O lugar de cada rosto
// sai da ordem em que ele chegou, então não precisa ser gravado. O índice 0 fica no centro.
// A espiral: o anel k começa k casas à direita do centro e gira no sentido anti-horário.
#pragma once

namespace telas {

struct Celula {
    int q = 0, r = 0;  // x = q + r/2, y = r * raiz(3)/2 (para baixo), em casas
};

// As 6 direções, anti-horário: 0 = direita, 1 = direita e cima, 2 = esquerda e cima, 3 = esquerda,
// 4 = esquerda e baixo, 5 = direita e baixo.
Celula vizinha(Celula c, int direcao);
int direcao(float dx, float dy);  // a mais próxima do gesto (dy para baixo)
int distancia(Celula a, Celula b);
Celula celula(int indice);
int indice_da(Celula c);

}  // namespace telas
