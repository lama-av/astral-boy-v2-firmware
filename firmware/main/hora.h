// A hora do toy. Guarda a hora mundial (UTC, como pede o contrato C7) e o fuso à parte.
// Hoje quem acerta é o comando `hora`; mais para a frente, o ninho.
#pragma once
#include <cstdint>
#include <ctime>

namespace hora {

void iniciar();                              // relógio da placa, ou o último horário conhecido
void conferir();                             // depois de um cochilo: acerta pelo relógio da placa
void passo();                                // guarda o horário conhecido de tempos em tempos
bool gravar();
uint32_t utc();                              // segundos Unix; 0 = o toy não sabe a hora
bool local_de(uint32_t utc, tm& d);          // um instante qualquer; false = data que não vale
int fuso_s();                                // o fuso em segundos
bool agora(tm& d);                           // data e hora locais; false = não sabe
int dias_desde(uint32_t data);               // dias do calendário local até hoje; -1 = não sabe
bool acertar(uint32_t utc, int fuso_min);    // fuso em minutos (Brasília = -180)
void comando(const char* args);              // `hora` mostra; `hora <unix> <fuso>` acerta; `hora atrasar` testa

}  // namespace hora
