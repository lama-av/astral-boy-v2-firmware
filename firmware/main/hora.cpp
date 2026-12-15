#include "hora.h"

#include <cstdio>
#include <ctime>
#include <sys/time.h>

#include "esp_log.h"
#include "nvs.h"
#include "placa.h"

namespace hora {

namespace {
const char* TAG = "hora";
constexpr uint32_t MINIMO = 1767225600;  // 01/01/2026: antes disso, ninguém acertou a hora
int fuso = 0;                            // minutos

void no_sistema(uint32_t s) {
    const timeval tv = {time_t(s), 0};
    settimeofday(&tv, nullptr);
}
int64_t local(uint32_t s) { return int64_t(s) + fuso * 60; }
}  // namespace

void iniciar() {
    nvs_handle_t h;
    if (nvs_open("hora", NVS_READONLY, &h) == ESP_OK) {
        int32_t f = 0;
        if (nvs_get_i32(h, "fuso", &f) == ESP_OK) fuso = int(f);
        nvs_close(h);
    }
    uint32_t s = 0;
    const bool da_placa = placa::ler_hora(s) && s >= MINIMO;
    if (da_placa) no_sistema(s);
    ESP_LOGI(TAG, "Relogio da placa: %s", da_placa ? "tem a hora" : "sem hora");
    comando("");
}

uint32_t utc() {
    const time_t t = time(nullptr);
    return t >= time_t(MINIMO) ? uint32_t(t) : 0;
}

bool agora(int& h, int& m) {
    const uint32_t s = utc();
    if (!s) return false;
    const int do_dia = int(local(s) % 86400);
    h = do_dia / 3600, m = do_dia / 60 % 60;
    return true;
}

int dias_desde(uint32_t data) {
    const uint32_t s = utc();
    if (!s || data < MINIMO || data > s) return -1;
    return int(local(s) / 86400 - local(data) / 86400);
}

bool acertar(uint32_t s, int fuso_min) {
    if (s < MINIMO || fuso_min < -12 * 60 || fuso_min > 14 * 60) return false;
    nvs_handle_t h;
    if (nvs_open("hora", NVS_READWRITE, &h) != ESP_OK) return false;
    const bool ok = nvs_set_i32(h, "fuso", fuso_min) == ESP_OK && nvs_commit(h) == ESP_OK;
    nvs_close(h);
    if (!ok) return false;
    fuso = fuso_min;
    no_sistema(s);
    if (!placa::acertar_hora(s)) ESP_LOGW(TAG, "A placa nao guardou: a hora se perde ao desligar");
    return true;
}

void comando(const char* args) {
    unsigned long s = 0;
    int f = 0;
    const int n = std::sscanf(args, "%lu %d", &s, &f);
    if (n > 0 && (n != 2 || !acertar(uint32_t(s), f))) {
        ESP_LOGW(TAG, "Nao acertou. Use: hora <segundos Unix> <fuso em minutos>");
        return;
    }
    if (!utc()) {
        ESP_LOGI(TAG, "O toy ainda nao sabe a hora");
        return;
    }
    const time_t l = time_t(local(utc()));
    tm d;
    gmtime_r(&l, &d);
    ESP_LOGI(TAG, "%02d/%02d/%d %02d:%02d:%02d (fuso %d min)", d.tm_mday, d.tm_mon + 1, d.tm_year + 1900, d.tm_hour,
             d.tm_min, d.tm_sec, fuso);
}

}  // namespace hora
