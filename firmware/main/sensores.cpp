#include "sensores.h"

#include <atomic>
#include <cmath>
#include <cstdio>

#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include "passos.h"
#include "placa.h"

namespace sensores {

namespace {

const char* TAG = "movimento";
movimento::Movimento::Aviso aviso_ = nullptr;
movimento::Movimento* mov = nullptr;
movimento::Eixos eixos;
QueueHandle_t fila = nullptr;
std::atomic<float> agitacao_{0}, olhar_x{0}, olhar_y{0};
std::atomic<float> peso_x{0}, peso_y{1}, tranco_x{0}, tranco_y{0}, inclina_x{0}, inclina_y{0};
std::atomic<bool> chacoalhando_{false}, virado_{false}, bruco_{false};
std::atomic<bool> numeros{false};
std::atomic<uint32_t> passos_{0};
jornada::Passos contador;
std::atomic<bool> pedido_calibrar{false};

// Calibrar: espera 3 s para a pessoa se ajeitar, depois mede 1 s parado.
struct {
    int etapa = 0;  // 0 nada, 1 em pé, 2 deitado
    double inicio = 0;
    float soma[3] = {}, soma2[3] = {};
    int n = 0;
    float em_pe[3] = {};
} cal;

void falar(const char* t) {
    if (aviso_) aviso_(t);
}

void comecar_etapa(int etapa, double agora) {
    cal.etapa = etapa;
    cal.inicio = agora;
    cal.n = 0;
    for (int i = 0; i < 3; i++) cal.soma[i] = cal.soma2[i] = 0;
    falar(etapa == 1 ? "Calibrar 1/2: segure o bichinho EM PE, com a tela de frente para voce, parado..."
                     : "Calibrar 2/2: agora deite ele na mesa com a TELA PARA CIMA, parado...");
}

void passo_calibrar(const float a[3], double agora) {
    if (pedido_calibrar.exchange(false)) comecar_etapa(1, agora);
    if (!cal.etapa || agora - cal.inicio < 3) return;
    for (int i = 0; i < 3; i++) {
        cal.soma[i] += a[i];
        cal.soma2[i] += a[i] * a[i];
    }
    if (++cal.n < 100) return;  // 1 s
    float media[3], tremido = 0;
    for (int i = 0; i < 3; i++) {
        media[i] = cal.soma[i] / cal.n;
        tremido += cal.soma2[i] / cal.n - media[i] * media[i];
    }
    if (tremido > .01f) {  // mexeu demais: mede de novo
        falar("Calibrar: mexeu, vou medir de novo.");
        comecar_etapa(cal.etapa, agora);
        return;
    }
    if (cal.etapa == 1) {
        for (int i = 0; i < 3; i++) cal.em_pe[i] = media[i];
        comecar_etapa(2, agora);
        return;
    }
    cal.etapa = 0;
    movimento::Eixos novo;
    char t[200];
    if (!movimento::calcular_eixos(cal.em_pe, media, novo)) {
        std::snprintf(t, sizeof(t),
                      "Calibrar: nao entendi (em pe %.2f %.2f %.2f, deitado %.2f %.2f %.2f). Tente de novo: calibrar",
                      cal.em_pe[0], cal.em_pe[1], cal.em_pe[2], media[0], media[1], media[2]);
        falar(t);
        return;
    }
    eixos = novo;
    *mov = movimento::Movimento(aviso_);  // recomeça com os eixos novos
    mov->falar_numeros = numeros;
    std::snprintf(t, sizeof(t),
                  "Calibrado! Eixos = {%d, %d, %d}. Para valer sempre: EIXOS_MOVIMENTO = {%d, %d, %d} em placa.h",
                  eixos.e[0], eixos.e[1], eixos.e[2], eixos.e[0], eixos.e[1], eixos.e[2]);
    falar(t);
}

void tarefa(void*) {
    TickType_t acordar = xTaskGetTickCount();
    int falhas = 0;
    while (true) {
        vTaskDelayUntil(&acordar, pdMS_TO_TICKS(10));  // 100 vezes por segundo
        float a[3], g[3];
        if (!placa::ler_movimento(a, g)) {
            if (++falhas == 50) ESP_LOGW(TAG, "O sensor parou de responder");
            continue;
        }
        falhas = 0;
        const double agora = esp_timer_get_time() / 1e6;
        passo_calibrar(a, agora);
        if (cal.etapa) {  // calibrando: sem gestos nem olhar
            olhar_x = 0;
            olhar_y = 0;
            inclina_x = 0;
            inclina_y = 0;
            continue;
        }
        contador.amostra(a[0], a[1], a[2], agora);
        passos_ = contador.total();
        mov->falar_numeros = numeros;
        const movimento::Amostra s = movimento::na_tela({a[0], a[1], a[2], g[0], g[1], g[2]}, eixos);
        const movimento::Gesto gesto = mov->amostra(s, agora);
        olhar_x = mov->olhar_x();
        olhar_y = mov->olhar_y();
        const float *p = mov->peso(), *l = mov->leitura();
        peso_x = p[0];
        peso_y = p[1];
        tranco_x = l[0] - p[0];
        tranco_y = l[1] - p[1];
        chacoalhando_ = mov->chacoalhando();
        agitacao_ = mov->agitacao();
        virado_ = mov->de_cabeca_para_baixo();
        bruco_ = mov->tela_para_baixo();
        inclina_x = mov->inclinacao()[0];
        inclina_y = mov->inclinacao()[1];
        if (gesto != movimento::Gesto::Nada) xQueueSend(fila, &gesto, 0);
    }
}

}  // namespace

bool iniciar(movimento::Movimento::Aviso aviso) {
    aviso_ = aviso;
    for (int i = 0; i < 3; i++) eixos.e[i] = placa::EIXOS_MOVIMENTO[i];
    if (!placa::iniciar_movimento()) return false;
    static movimento::Movimento m(aviso);
    mov = &m;
    fila = xQueueCreate(8, sizeof(movimento::Gesto));
    xTaskCreatePinnedToCore(tarefa, "movimento", 4096, nullptr, 4, nullptr, 1);
    return true;
}

bool proximo(movimento::Gesto& g) { return fila && xQueueReceive(fila, &g, 0) == pdTRUE; }

void olhar(float& x, float& y) {
    x = olhar_x;
    y = olhar_y;
}

void fisica(float peso[2], float tranco[2], float inclina[2], bool& chacoalhando) {
    inclina[0] = inclina_x;
    inclina[1] = inclina_y;
    peso[0] = peso_x;
    peso[1] = peso_y;
    tranco[0] = tranco_x;
    tranco[1] = tranco_y;
    chacoalhando = chacoalhando_;
}

bool virado() { return virado_; }
bool tela_para_baixo() { return bruco_; }
uint32_t passos() { return passos_; }
float agitacao() { return agitacao_; }

void falar_numeros(bool sim) { numeros = sim; }
bool falando_numeros() { return numeros; }

void calibrar() { pedido_calibrar = true; }

}  // namespace sensores
