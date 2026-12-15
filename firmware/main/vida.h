// O tempo de vida do toy: soma só o tempo ligado ou dormindo. Desligado, ele não envelhece.
// Não depende de calendário, bateria do relógio nem Wi-Fi (docs/origem/handoff-idade-1512.md).
#pragma once
#include <cstdint>

namespace vida {

void iniciar();        // antes de hora::iniciar(), que mexe no relógio do sistema
uint32_t segundos();
void passo();          // grava de tempos em tempos
bool gravar();
[[noreturn]] void dormir(int segundos);  // grava e entra em sono profundo; 0 = até um toque
void comando();        // `vida`

}  // namespace vida
