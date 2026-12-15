// O tempo de vida do toy: soma só o tempo ligado ou dormindo. Desligado, ele não envelhece.
// Não depende de calendário, bateria do relógio nem Wi-Fi (docs/origem/handoff-idade-1512.md).
#pragma once
#include <cstdint>

namespace vida {

void iniciar();        // antes de hora::iniciar(), que mexe no relógio do sistema
uint32_t segundos();
void passo();          // grava de tempos em tempos
bool gravar();
void dormir(int segundos);  // teste: sono profundo; acorda sozinho ou no PWR, reiniciando
void comando();        // `vida`

}  // namespace vida
