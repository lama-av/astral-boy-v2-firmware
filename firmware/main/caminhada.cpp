#include "caminhada.h"

#include "esp_log.h"
#include "jornada.h"
#include "nvs.h"
#include "placa.h"
#include "sensores.h"

namespace caminhada {

namespace {
const char* TAG = "jornada";
constexpr double OLHAR_S = 1, GUARDAR_S = 300;
uint32_t soma = 0, gravada = 0;  // o total, e o que está na flash
uint32_t lido = 0;               // a última leitura do contador, que começa do zero ao ligar
double prox = 0, guardou_em = 0;

bool do_sensor = false;          // quem conta: o sensor (até com o chip dormindo) ou a tarefa do movimento
}  // namespace

void iniciar() {
    uint32_t n;
    do_sensor = placa::ler_passos(n);
    nvs_handle_t h;
    if (nvs_open("jornada", NVS_READONLY, &h) == ESP_OK) {
        nvs_get_u32(h, "passos", &soma);
        nvs_close(h);
    }
    gravada = soma;
    relatar();
}

uint32_t total() { return soma; }

void guardar() {
    if (soma == gravada) return;
    placa::esperar_envio();  // gravar na flash para os dois núcleos por um instante
    nvs_handle_t h;
    if (nvs_open("jornada", NVS_READWRITE, &h) != ESP_OK) return;
    if (nvs_set_u32(h, "passos", soma) == ESP_OK && nvs_commit(h) == ESP_OK) gravada = soma;
    else ESP_LOGW(TAG, "Nao guardou os passos");
    nvs_close(h);
}

bool passo(double agora) {
    if (agora < prox) return false;
    prox = agora + OLHAR_S;
    uint32_t n = 0;
    if (!placa::ler_passos(n)) {
        if (do_sensor) return false;  // só uma leitura que falhou
        n = sensores::passos();
    }
    if (n < lido) lido = n;
    const uint32_t novos = n - lido;
    lido = n;
    if (novos) {
        const int antes = jornada::onde(soma).fase;
        soma += novos;
        const jornada::Lugar l = jornada::onde(soma);
        if (l.fase != antes) {
            ESP_LOGI(TAG, "Alcancou uma estrela: agora na fase %d.%d", l.signo + 1, l.estrela + 1);
            guardar();
            guardou_em = agora;
        }
    }
    if (agora - guardou_em >= GUARDAR_S) {
        guardou_em = agora;
        guardar();
    }
    return novos > 0;
}

void somar(int passos) {
    soma = passos < 0 && uint32_t(-passos) > soma ? 0 : soma + passos;
    guardar();
    relatar();
}

void relatar() {
    const jornada::Lugar l = jornada::onde(soma);
    uint32_t n = 0;
    placa::ler_passos(n);
    if (l.acabou()) ESP_LOGI(TAG, "%u passos: completou os 12 signos", unsigned(soma));
    else ESP_LOGI(TAG, "%u passos: signo %d, fase %d.%d, %u de %u", unsigned(soma), l.signo + 1, l.signo + 1, l.estrela + 1,
                  unsigned(l.andou), unsigned(l.meta));
    ESP_LOGI(TAG, "Desde que ligou: o sensor contou %d%s; o programa, %u", int(n), do_sensor ? "" : " (nao conta)",
             unsigned(sensores::passos()));
}

}  // namespace caminhada
