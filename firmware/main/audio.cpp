// Som na placa: ver audio.h.
#include "audio.h"

#include <atomic>

#include "esp_log.h"
#include "esp_random.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include "placa.h"

namespace audio {

namespace {

const char* TAG = "audio";
constexpr int PEDACO_SOM = placa::TAXA_ALTO_FALANTE / 100;  // 10 ms
constexpr double FILA_SAINDO = 0.12;  // o que já foi para a fila do alto-falante leva até isso para sair

static_assert(placa::TAXA_MICROFONE == ouvidos::Ouvidos::TAXA, "os ouvidos esperam 16 000 amostras por segundo");

constexpr int CALAR = -2;
std::atomic<int> pedido{-1};           // som pedido (-1 = nenhum)
std::atomic<bool> tocando_{false};
std::atomic<float> volume_{.49f};
std::atomic<bool> numeros{false};
std::atomic<bool> escutar_proprio{false};
QueueHandle_t fila = nullptr;
ouvidos::Ouvidos::Aviso aviso_ = nullptr;

void tarefa_som(void*) {
    static sons::Sintetizador sint(placa::TAXA_ALTO_FALANTE, esp_random());
    int16_t buf[PEDACO_SOM];
    double fim = 0;  // até quando a fila ainda está saindo
    while (true) {
        const int p = pedido.exchange(-1);
        if (p >= 0) {
            sint.tocar(sons::Som(p));
            tocando_ = true;
        } else if (p == CALAR) {
            sint.parar();
        }
        if (sint.tocando()) {
            sint.volume = volume_;
            sint.gerar(buf, PEDACO_SOM);
            placa::tocar(buf, PEDACO_SOM);  // espera lugar na fila: é o que dá o ritmo
            fim = agora() + FILA_SAINDO;
        } else {
            if (tocando_ && agora() >= fim) {
                placa::parar_som();
                tocando_ = false;
                escutar_proprio = false;  // fim do teste dos ouvidos
            }
            vTaskDelay(pdMS_TO_TICKS(5));
        }
    }
}

void tarefa_ouvidos(void*) {
    static ouvidos::Ouvidos ouv(aviso_);
    int16_t pcm[ouvidos::Ouvidos::PEDACO];
    while (true) {
        if (placa::ler_microfone(pcm, ouvidos::Ouvidos::PEDACO) < ouvidos::Ouvidos::PEDACO) continue;
        ouv.falar_numeros = numeros;
        const bool proprio = tocando_ && !escutar_proprio;
        const ouvidos::Ouviu r = ouv.pedaco(pcm, agora(), proprio);
        if (r != ouvidos::Ouviu::Nada) {
            const Ouvido o{r, ouv.bpm(), ouv.batida()};
            xQueueSend(fila, &o, 0);
        }
    }
}

}  // namespace

double agora() { return double(esp_timer_get_time()) * 1e-6; }

void iniciar(ouvidos::Ouvidos::Aviso aviso) {
    aviso_ = aviso;
    fila = xQueueCreate(8, sizeof(Ouvido));
    // segundo núcleo (1); o desenho fica no primeiro (0)
    xTaskCreatePinnedToCore(tarefa_som, "som", 4096, nullptr, 6, nullptr, 1);
    xTaskCreatePinnedToCore(tarefa_ouvidos, "ouvidos", 4096, nullptr, 5, nullptr, 1);
    ESP_LOGI(TAG, "Ouvidos e alto-falante ligados");
}

void tocar(sons::Som s) {
    tocando_ = true;  // já conta como tocando, para os ouvidos não se assustarem com o começo
    pedido = int(s);
}

void calar() { pedido = CALAR; }

bool tocando() { return tocando_; }
void volume(float v) { volume_ = v; }

bool proximo(Ouvido& o) { return fila && xQueueReceive(fila, &o, 0) == pdTRUE; }

void falar_numeros(bool sim) { numeros = sim; }
bool falando_numeros() { return numeros; }

void testar_ouvidos() {
    escutar_proprio = true;
    tocar(sons::Som::Danca);
}

}  // namespace audio
