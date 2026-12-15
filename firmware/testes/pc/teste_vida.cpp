// Teste da conta do tempo de vida (docs/origem/handoff-idade-1512.md).
#include <cstdio>

#include "vida_conta.h"

int falhas = 0;
void confere(bool ok, const char* o_que) {
    std::printf("  %-6s %s\n", ok ? "OK" : "FALHOU", o_que);
    if (!ok) falhas++;
}

int main() {
    using vida::dormido;
    confere(dormido(1000, 1300, 320) == 300, "dormiu 5 min: vale o relogio da placa");
    confere(dormido(0, 1300, 320) == 320, "a placa nao sabia a hora ao dormir: vale o do chip");
    confere(dormido(1000, 0, 320) == 320, "o relogio da placa parou: vale o do chip");
    confere(dormido(1000, 900, 320) == 320, "o relogio da placa andou para tras: vale o do chip");
    confere(dormido(1000, 900000, 320) == 320, "o relogio da placa deu um salto: vale o do chip");
    confere(dormido(946684800, 946684802, 320) == 320, "o relogio da placa recomecou: vale o do chip");

    vida::Conta c;
    c.comecar(600);
    confere(c.total(600) == 1200, "10 min guardados + 10 min ligado = 20 min");
    confere(!c.hora_de_gravar(vida::GRAVA_VIDA_S - 1) && c.hora_de_gravar(vida::GRAVA_VIDA_S), "grava a cada intervalo");
    // corte seco depois de 2 h: simula ligar, gravar quando pede e perder a energia
    uint32_t flash = 0;
    vida::Conta d;
    d.comecar(flash);
    for (int s = 0; s < 7200 - 1; s++)
        if (d.hora_de_gravar(s)) d.gravou(flash = d.total(s));
    confere(flash >= 7200 - 2 * vida::GRAVA_VIDA_S && flash >= 3600, "corte seco depois de 2 h: sobra pelo menos 1 h");
    std::printf("%s (%d falhas)\n", falhas ? "FALHOU" : "PASSOU", falhas);
    return falhas ? 1 : 0;
}
