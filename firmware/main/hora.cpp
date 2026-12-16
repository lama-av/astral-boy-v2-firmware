#include "hora.h"

#include <cstdio>
#include <cstring>
#include <ctime>
#include <sys/time.h>

#include "esp_log.h"
#include "hora_conta.h"
#include "nvs.h"
#include "placa.h"

namespace hora {

namespace {
const char* TAG = "hora";
int fuso = 0;           // minutos
uint32_t gravada = 0;   // o último horário conhecido, na flash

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
        nvs_get_u32(h, "ultima", &gravada);
        nvs_close(h);
    }
    uint32_t lida = 0;
    if (!placa::ler_hora(lida)) lida = 0;
    if (const uint32_t s = ao_ligar(lida, gravada)) {
        no_sistema(s);
        if (s != lida) {
            ESP_LOGW(TAG, "Relogio da placa %s: voltou ao ultimo horario conhecido", lida ? "atrasado" : "sem hora");
            placa::acertar_hora(s);
        }
        if (!gravada) gravar();
    }
    comando("");
}

void conferir() {
    const uint32_t s = utc();
    uint32_t lida = 0;
    if (!s || !placa::ler_hora(lida)) return;
    const uint32_t vale = ja_ligado(lida, s);
    if (vale == lida) {
        if (lida != s) no_sistema(lida);
        return;
    }
    ESP_LOGW(TAG, "Relogio da placa %ld s fora: acertado pelo do chip", long(int64_t(lida) - int64_t(s)));
    placa::acertar_hora(s);
}

bool gravar() {
    const uint32_t s = utc();
    if (!s) return false;
    nvs_handle_t h;
    if (nvs_open("hora", NVS_READWRITE, &h) != ESP_OK) return false;
    const bool ok = nvs_set_u32(h, "ultima", s) == ESP_OK && nvs_commit(h) == ESP_OK;
    nvs_close(h);
    gravada = s;  // se falhou, tenta de novo no próximo intervalo
    if (!ok) ESP_LOGW(TAG, "Nao guardou o horario conhecido");
    return ok;
}

void passo() {
    const uint32_t s = utc();
    if (!s || (s >= gravada && s - gravada < GRAVA_HORA_S)) return;
    placa::esperar_envio();  // gravar na flash para os dois núcleos por um instante
    gravar();
}

uint32_t utc() {
    const time_t t = time(nullptr);
    return t >= time_t(MINIMO) ? uint32_t(t) : 0;
}

int fuso_s() { return fuso * 60; }

bool agora(tm& d) { return local_de(utc(), d); }

bool local_de(uint32_t s, tm& d) {
    if (s < MINIMO) return false;
    const time_t l = time_t(local(s));
    gmtime_r(&l, &d);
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
    gravar();  // acertar à mão pode voltar no tempo: corrige uma hora errada
    if (!placa::acertar_hora(s)) ESP_LOGW(TAG, "Sem relogio na placa: o tempo desligado nao conta");
    return true;
}

void comando(const char* args) {
    if (std::strcmp(args, "atrasar") == 0) {  // teste: o relógio da placa perde 1 dia
        const uint32_t agora_s = utc();
        if (agora_s && placa::acertar_hora(agora_s - 86400))
            ESP_LOGI(TAG, "Relogio da placa atrasado 1 dia. Reinicie e veja `idade`");
        return;
    }
    unsigned long s = 0;
    int f = 0;
    const int n = std::sscanf(args, "%lu %d", &s, &f);
    if (n > 0 && (n != 2 || !acertar(uint32_t(s), f))) {
        ESP_LOGW(TAG, "Nao acertou. Use: hora <segundos Unix> <fuso em minutos>");
        return;
    }
    tm d;
    if (!agora(d)) {
        ESP_LOGI(TAG, "O toy ainda nao sabe a hora");
        return;
    }
    ESP_LOGI(TAG, "%02d/%02d/%d %02d:%02d:%02d (fuso %d min)", d.tm_mday, d.tm_mon + 1, d.tm_year + 1900, d.tm_hour,
             d.tm_min, d.tm_sec, fuso);
}

}  // namespace hora
