// Astral Boy v2 — Etapa 1
// Portão: um círculo de 240 px com borda lisa e cantos pretos (a tela redonda
// da Waveshare simulada na tela quadrada), com um círculo menor "respirando"
// e uma bochecha cortada pela borda, para conferir a borda lisa e o recorte.
#include <cmath>
#include <cstdint>
#include <cstdio>

#include "esp_app_desc.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "placa.h"

namespace {

const char* TAG = "astral";

struct Cor {
    float r, g, b;  // 0 a 255
};

// Cores provisórias (o rosto de verdade vem da Nebulosa na etapa 3).
constexpr Cor PRETO = {0, 0, 0};
constexpr Cor CEU = {27, 31, 59};        // fundo do rosto
constexpr Cor BRANCO = {242, 238, 230};  // círculo que respira
constexpr Cor ROSA = {240, 120, 150};    // bochecha

// Converte para RGB565 com os dois bytes trocados (a tela recebe o byte alto primeiro).
inline uint16_t para565(const Cor& c) {
    uint16_t v = (uint16_t(c.r) >> 3) << 11 | (uint16_t(c.g) >> 2) << 5 | (uint16_t(c.b) >> 3);
    return uint16_t((v >> 8) | (v << 8));
}

inline Cor misturar(const Cor& fundo, const Cor& frente, float a) {
    return {fundo.r + (frente.r - fundo.r) * a, fundo.g + (frente.g - fundo.g) * a,
            fundo.b + (frente.b - fundo.b) * a};
}

// Quanto do pixel (x, y) está dentro do círculo: 0 fora, 1 dentro, fração na borda.
// É isso que deixa a borda lisa em vez de serrilhada.
inline float cobertura_circulo(float x, float y, float cx, float cy, float r) {
    float d = std::sqrt((x - cx) * (x - cx) + (y - cy) * (y - cy));
    float c = r + 0.5f - d;
    return c < 0.f ? 0.f : (c > 1.f ? 1.f : c);
}

void desenhar(uint16_t* quadro, int w, int h, float t) {
    const float cx = (w - 1) * 0.5f, cy = (h - 1) * 0.5f;
    const float r_tela = w * 0.5f;                                   // a "tela redonda"
    const float r_resp = w * (0.17f + 0.03f * std::sin(t * 2.0f));  // respira a ~0,3 Hz
    const float bx = cx + w * 0.40f, by = cy + w * 0.22f, br = w * 0.16f;  // bochecha na borda

    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            float mascara = cobertura_circulo(x, y, cx, cy, r_tela);
            if (mascara <= 0.f) {
                quadro[y * w + x] = para565(PRETO);
                continue;
            }
            Cor c = CEU;
            c = misturar(c, ROSA, cobertura_circulo(x, y, bx, by, br));
            c = misturar(c, BRANCO, cobertura_circulo(x, y, cx, cy, r_resp));
            c = misturar(PRETO, c, mascara);  // recorte redondo com borda lisa
            quadro[y * w + x] = para565(c);
        }
    }
}

}  // namespace

extern "C" void app_main(void) {
    ESP_LOGI(TAG, "Astral Boy v2 - versao %s", esp_app_get_description()->version);
    placa::iniciar();

    const int w = placa::largura(), h = placa::altura();
    // Etapa 1: o quadro fica na RAM interna (115 KB) para ir direto para a tela.
    // Nas próximas etapas ele passa para a PSRAM, com pedaços pequenos em trânsito.
    auto* quadro = static_cast<uint16_t*>(
        heap_caps_malloc(w * h * sizeof(uint16_t), MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL));
    if (quadro == nullptr) {
        ESP_LOGE(TAG, "Sem memoria para o quadro");
        return;
    }

    int quadros = 0;
    int64_t inicio = esp_timer_get_time(), ultimo_aviso = inicio;
    while (true) {
        float t = (esp_timer_get_time() - inicio) / 1e6f;
        desenhar(quadro, w, h, t);
        placa::enviar_quadro(quadro);
        quadros++;

        int64_t agora = esp_timer_get_time();
        if (agora - ultimo_aviso >= 1000000) {
            ESP_LOGI(TAG, "%d quadros por segundo", quadros);
            quadros = 0;
            ultimo_aviso = agora;
        }
        vTaskDelay(1);  // deixa as outras tarefas respirarem
    }
}
