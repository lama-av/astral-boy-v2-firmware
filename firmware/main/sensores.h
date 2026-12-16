// Movimento na placa (etapa 7): uma tarefa lê o acelerômetro 100 vezes por segundo, no segundo
// núcleo do chip, e passa as leituras pelo Movimento (gestos e olhar).
// Só usa placa.h: funciona em qualquer placa.
#pragma once
#include "movimento.h"

namespace sensores {

// Liga o sensor e a tarefa. Devolve false (e o bichinho segue sem movimento) se o sensor não
// respondeu. `aviso` recebe as mensagens (para o monitor serial).
bool iniciar(movimento::Movimento::Aviso aviso);

// Próximo gesto. Devolve false se não tem nenhum.
bool proximo(movimento::Gesto& g);

// Para onde os olhos escorregam agora (-1 a 1; y positivo = para baixo).
void olhar(float& x, float& y);

// Para a física do rosto (eixos da tela, em g): o peso e o tranco (aceleração além do peso), e
// quanto está inclinado em relação ao normal, e se está chacoalhando (vai e volta forte).
void fisica(float peso[2], float tranco[2], float inclina[2], bool& chacoalhando);

// De cabeça para baixo; com a tela contra a mesa.
bool virado();
bool tela_para_baixo();
uint32_t passos();  // contados pelo programa desde que ligou (só acordado)
float agitacao();  // g além do peso; parado na mesa fica abaixo de 0,04

// A cada 0,5 s, manda os números do sensor.
void falar_numeros(bool sim);
bool falando_numeros();

// Descobre como o sensor está montado: pede para segurar em pé e depois deitado (com a tela para
// cima), parado, e mostra a linha para gravar em placa.h. Vale até desligar.
void calibrar();

}  // namespace sensores
