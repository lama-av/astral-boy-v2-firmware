#include "vida.h"

#include <ctime>

#include "esp_attr.h"
#include "esp_log.h"
#include "esp_system.h"
#include "esp_timer.h"
#include "nvs.h"
#include "placa.h"
#include "vida_conta.h"

namespace vida {

namespace {
const char* TAG = "vida";
constexpr uint32_t MARCA = 0x56494441;
constexpr uint32_t EPOCA = 946684800;  // 01/01/2000: só para o relógio da placa contar, não é a hora
Conta conta;

// Sobrevive ao sono profundo, mas não a ficar sem energia.
RTC_DATA_ATTR struct {
    uint32_t marca, vida, placa;
    int64_t chip;
} sono;

double ligado() { return esp_timer_get_time() / 1e6; }
}  // namespace

void iniciar() {
    uint32_t guardado = 0;
    nvs_handle_t h;
    if (nvs_open("vida", NVS_READONLY, &h) == ESP_OK) {
        nvs_get_u32(h, "s", &guardado);
        nvs_close(h);
    }
    if (esp_reset_reason() == ESP_RST_DEEPSLEEP && sono.marca == MARCA) {
        const int64_t chip = int64_t(time(nullptr)) - sono.chip;
        uint32_t agora = 0;
        if (!placa::ler_hora(agora)) agora = 0;
        const uint32_t d = dormido(sono.placa, agora, chip > 0 ? uint32_t(chip) : 0);
        ESP_LOGI(TAG, "Dormiu %lu s (relogio da placa %ld, do chip %lld)", (unsigned long)d,
                 sono.placa && agora ? long(agora - sono.placa) : -1L, (long long)chip);
        guardado = sono.vida + d;
    }
    sono.marca = 0;
    conta.comecar(guardado);
    comando();
}

uint32_t segundos() { return conta.total(ligado()); }

bool gravar() {
    const uint32_t t = segundos();
    nvs_handle_t h;
    if (nvs_open("vida", NVS_READWRITE, &h) != ESP_OK) return false;
    const bool ok = nvs_set_u32(h, "s", t) == ESP_OK && nvs_commit(h) == ESP_OK;
    nvs_close(h);
    conta.gravou(t);  // se falhou, tenta de novo no próximo intervalo
    if (!ok) ESP_LOGW(TAG, "Nao gravou o tempo de vida");
    return ok;
}

void passo() {
    if (!conta.hora_de_gravar(ligado())) return;
    placa::esperar_envio();  // gravar na flash para os dois núcleos por um instante
    gravar();
}

void dormir(int s) {
    gravar();
    uint32_t p = 0;
    if (!placa::ler_hora(p)) p = placa::acertar_hora(EPOCA) ? EPOCA : 0;
    sono = {MARCA, segundos(), p, int64_t(time(nullptr))};
    if (s) ESP_LOGI(TAG, "Dormindo %d s", s);
    else ESP_LOGI(TAG, "Dormindo ate um toque");
    placa::dormir(s);
}

void comando() {
    const unsigned long t = segundos();
    ESP_LOGI(TAG, "Tempo de vida: %lu dias, %02lu:%02lu:%02lu (%lu s)", t / 86400, t / 3600 % 24, t / 60 % 60, t % 60, t);
}

}  // namespace vida
