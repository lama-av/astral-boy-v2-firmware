// Teste da hora, da idade e da bateria (docs/origem/handoff-idade-1512.md).
#include <cstdio>

#include "bateria_conta.h"
#include "hora_conta.h"

int falhas = 0;
void confere(bool ok, const char* o_que) {
    std::printf("  %-6s %s\n", ok ? "OK" : "FALHOU", o_que);
    if (!ok) falhas++;
}

int main() {
    using namespace hora;
    const uint32_t t = 1797400000, dia = 86400;
    confere(ao_ligar(t + 600, t) == t + 600, "10 min desligado: vale o relogio da placa");
    confere(ao_ligar(0, t) == t, "o relogio perdeu a hora: volta ao ultimo conhecido");
    confere(ao_ligar(t - dia, t) == t, "o relogio atrasou 1 dia: nao volta no tempo");
    confere(ao_ligar(946684800, 0) == 0 && ao_ligar(0, 0) == 0, "ninguem acertou a hora: nao sabe");
    confere(ja_ligado(t + 3, t) == t + 3 && ja_ligado(t - 3, t) == t - 3, "depois do cochilo: acerta a diferenca pequena");
    confere(ja_ligado(t - dia, t) == t && ja_ligado(t + dia, t) == t, "salto do relogio com o toy ligado: nao vale");
    confere(idade(t, t + 100 * dia) == 100 * int64_t(dia), "idade: 100 dias");
    confere(idade(0, t) == -1 && idade(t, t - 1) == -1 && idade(t, 0) == -1, "idade: sem data ou sem hora, nao sabe");
    using bateria::voltou;
    confere(!voltou(0, 3.5f) && !voltou(3.50f, 3.53f) && !voltou(3.5f, 3.4f), "5%: bateria descansando nao e carregador");
    confere(voltou(3.5f, 3.6f) && voltou(0, 4.1f), "5%: salto de tensao e carregador");
    confere(!voltou(0, 0) && !voltou(3.5f, 0), "5%: leitura ruim nao acorda");
    using bateria::carga;
    bool sobe = true;
    for (float v = 3; v < 4.3f; v += .01f) sobe &= carga(v + .01f) >= carga(v);
    confere(sobe && carga(3) == 0 && carga(4.2f) == 100 && carga(3.82f) > 45 && carga(3.82f) < 55, "carga: de 0 a 100, sempre subindo");
    const auto rodar = [](float volts, bool usb, double segundos) {
        bateria::Conta b;
        for (double t = 0; t <= segundos; t += 5) b.leu(volts, usb, t);
        return b.critica(segundos);
    };
    confere(!rodar(3.4f, false, 55) && rodar(3.4f, false, 60), "bateria no fim por 1 min: dorme");
    confere(!rodar(3.4f, true, 600), "bateria no fim, mas no USB: nao dorme");
    confere(!rodar(3.7f, false, 600), "bateria em 20%: nao dorme");
    confere(!rodar(0, false, 600), "sem bateria ou leitura ruim: nao dorme");
    bateria::Conta b;
    for (int i = 0; i < 200; i++) b.leu(i % 10 ? 3.6f : 3.3f, false, i * 5);
    confere(!b.critica(1000), "quedas curtas de tensao: nao dorme");
    std::printf("%s (%d falhas)\n", falhas ? "FALHOU" : "PASSOU", falhas);
    return falhas ? 1 : 0;
}
