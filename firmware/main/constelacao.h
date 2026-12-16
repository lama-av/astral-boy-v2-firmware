// A Constelação guardada na flash: a Colecao (C++ puro) sobre um NVS próprio, na partição "colecao".
#pragma once
#include "colecao.h"
#include "encontros.h"
#include "sorteio.h"

namespace constelacao {

inline constexpr int MAX_REGISTROS = 600;  // handoff-ux-1512-camera.md
inline constexpr int MAX_TESTE = 300;       // a gaveta de teste divide a mesma flash

// Abre a memória e carrega a coleção. false = sem coleção; o resto do toy funciona igual.
// Nunca apaga nada sozinha, nem se a memória estiver estranha.
bool iniciar();

// colecao | colecao lista | colecao guardar | colecao ativar <n>
// Teste, numa gaveta separada da de verdade: colecao teste | conferir | tortura | limpar
void comando(const char* args, const nebulosa::Nascido& atual);

// As coleções, para as telas mostrarem (nullptr = não abriu). A de teste é a do `colecao teste`.
const colecao::Colecao* minha_colecao();
const colecao::Colecao* colecao_de_teste();
// A vaga deste bichinho na sua coleção, ou -1.
int vaga_de(const nebulosa::Nascido& n);
// A vaga do próximo bichinho seu depois deste, dando a volta; -1 = não tem outro.
int proximo_meu(const nebulosa::Nascido& n);
// Guarda o bichinho, se ainda não está. A vaga dele, ou -1 se não deu.
int guardar(const nebulosa::Nascido& n);
bool ativar(int vaga);
// Chegou o cartão de outro toy: guarda a carta cinza ou conta o reencontro. Grava na flash só se não for Nada.
encontros::Resultado encontrar(const encontros::Cartao& c, uint32_t origem);
// O cartão deste bichinho, para mandar aos outros toys.
bool cartao_de(const nebulosa::Nascido& n, encontros::Cartao& c);

}  // namespace constelacao
