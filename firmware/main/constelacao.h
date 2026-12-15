// A Constelação guardada na flash: a Colecao (C++ puro) sobre um NVS próprio, na partição "colecao".
#pragma once
#include "colecao.h"
#include "sorteio.h"

namespace constelacao {

// PROPOSTA: o limite por aparelho ainda está em aberto; 300 é o número do portão do handoff.
inline constexpr int MAX_REGISTROS = 300;

// Abre a memória e carrega a coleção. false = sem coleção; o resto do toy funciona igual.
// Nunca apaga nada sozinha, nem se a memória estiver estranha.
bool iniciar();

// colecao | colecao lista | colecao guardar | colecao ativar <n>
// Teste, numa gaveta separada da de verdade: colecao teste | conferir | tortura | limpar
void comando(const char* args, const nebulosa::Nascido& atual);

}  // namespace constelacao
