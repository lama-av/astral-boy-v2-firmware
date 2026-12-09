// Astral Boy v2 — Etapa 2
// Portão: o rosto padrão do editor (AB-3F9C-21E7-P, neutro e parado) na tela, sem serrilhado,
// igual ao print do editor (firmware/docs/etapa2-editor-240.png).
// O rosto vem de main/rosto_teste.h, gravado do editor pela ferramenta ferramentas/rosto-teste.
// Ele é redesenhado a cada quadro, mesmo parado, para medir quanto o desenhador custa.
#include <cstdint>

#include "desenho.h"
#include "esp_app_desc.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "placa.h"
#include "rosto_teste.h"

namespace {

const char* TAG = "astral";

}  // namespace

extern "C" void app_main(void) {
    ESP_LOGI(TAG, "Astral Boy v2 - versao %s", esp_app_get_description()->version);
    placa::iniciar();

    const int w = placa::largura(), h = placa::altura();
    // O quadro de desenho (cores + rascunho + recorte, ~450 KB) fica na PSRAM.
    // O quadro que vai para a tela (115 KB, RGB565) fica na RAM interna, para o DMA.
    void* memoria = heap_caps_malloc(desenho::Quadro::bytes_necessarios(w, h), MALLOC_CAP_SPIRAM);
    auto* envio = static_cast<uint16_t*>(
        heap_caps_malloc(w * h * sizeof(uint16_t), MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL));
    if (memoria == nullptr || envio == nullptr) {
        ESP_LOGE(TAG, "Sem memoria para os quadros");
        return;
    }
    desenho::Quadro quadro(w, h, memoria);
    quadro.definir_escala(w / 412.f);  // o editor desenha num quadrado de 412

    int quadros = 0;
    int64_t t_desenho = 0, t_conversao = 0, t_envio = 0;
    int64_t ultimo_aviso = esp_timer_get_time();
    while (true) {
        int64_t t0 = esp_timer_get_time();
        quadro.limpar({0, 0, 0});
        desenho::desenhar_lista(quadro, rosto_teste::LISTA);
        quadro.cantos_redondos();
        int64_t t1 = esp_timer_get_time();
        quadro.para_rgb565(envio);
        int64_t t2 = esp_timer_get_time();
        placa::enviar_quadro(envio);
        int64_t t3 = esp_timer_get_time();
        t_desenho += t1 - t0;
        t_conversao += t2 - t1;
        t_envio += t3 - t2;
        quadros++;

        if (t3 - ultimo_aviso >= 1000000) {
            ESP_LOGI(TAG, "%d quadros por segundo | por quadro: desenho %.1f ms, conversao %.1f ms, envio %.1f ms",
                     quadros, t_desenho / 1000.f / quadros, t_conversao / 1000.f / quadros,
                     t_envio / 1000.f / quadros);
            quadros = 0;
            t_desenho = t_conversao = t_envio = 0;
            ultimo_aviso = t3;
        }
        vTaskDelay(1);  // deixa as outras tarefas respirarem
    }
}
