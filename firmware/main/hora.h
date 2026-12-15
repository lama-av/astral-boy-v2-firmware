// A hora do toy. Guarda a hora mundial (UTC, como pede o contrato C7) e o fuso à parte.
// Hoje quem acerta é o comando `hora`; mais para a frente, o ninho.
#pragma once
#include <cstdint>
#include <ctime>

namespace hora {

void iniciar();                              // busca a hora no relógio da placa
uint32_t utc();                              // segundos Unix; 0 = o toy não sabe a hora
bool agora(tm& d);                           // data e hora locais; false = não sabe
int dias_desde(uint32_t data);               // dias do calendário local até hoje; -1 = não sabe
bool acertar(uint32_t utc, int fuso_min);    // fuso em minutos (Brasília = -180)
void comando(const char* args);              // `hora` mostra; `hora <unix> <fuso>` acerta

}  // namespace hora
