#include "radio.h"

#include <atomic>
#include <cstring>

#include "esp_event.h"
#include "esp_timer.h"
#include "esp_log.h"
#include "esp_now.h"
#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"

namespace radio {

namespace {

const char* TAG = "radio";
constexpr uint8_t CANAL = 1;  // todos os toys no mesmo canal, para se ouvirem
constexpr uint8_t TODOS[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

QueueHandle_t fila = nullptr;
bool pronto = false, ligado_ = false;
int arquetipos = 0;
std::atomic<unsigned> mandou{0}, falhou{0}, ouviu{0}, estranhos{0}, ois{0}, respostas{0};
portMUX_TYPE trava = portMUX_INITIALIZER_UNLOCKED;
uint8_t meu[encontros::TAM_CARTAO];
bool tenho_meu = false;

bool ok(esp_err_t e, const char* o_que) {
    if (e != ESP_OK) ESP_LOGW(TAG, "%s: %s", o_que, esp_err_to_name(e));
    return e == ESP_OK;
}

// Roda na tarefa do Wi-Fi: só confere e põe na fila.
void recebeu(const esp_now_recv_info_t* de, const uint8_t* dados, int n) {
    Chegou c;
    c.e_recado = n > 0 && encontros::ler(dados, size_t(n), c.recado);
    if (!c.e_recado) {
        bool responda = false;
        if (n < 0 || !encontros::ler(dados, size_t(n), arquetipos, c.cartao, &responda)) {
            estranhos++;
            return;
        }
        ouviu++;
        if (responda) {  // ele só escuta por um instante: responde daqui mesmo
            uint8_t b[encontros::TAM_CARTAO];
            portENTER_CRITICAL(&trava);
            const bool tem = tenho_meu;
            std::memcpy(b, meu, sizeof(b));
            portEXIT_CRITICAL(&trava);
            if (tem && esp_now_send(TODOS, b, sizeof(b)) == ESP_OK) respostas++;
        }
    }
    c.origem = contratos::id_aparelho(de->src_addr);
    c.sinal = int8_t(de->rx_ctrl->rssi);
    xQueueSend(fila, &c, 0);  // fila cheia: ele manda de novo daqui a pouco
}

}  // namespace

bool iniciar(int n_arquetipos) {
    arquetipos = n_arquetipos;
    fila = xQueueCreate(8, sizeof(Chegou));
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    cfg.nvs_enable = 0;
    const esp_err_t e = esp_event_loop_create_default();
    pronto = fila && (e == ESP_OK || e == ESP_ERR_INVALID_STATE) && ok(esp_wifi_init(&cfg), "iniciar") &&
             ok(esp_wifi_set_storage(WIFI_STORAGE_RAM), "memoria") && ok(esp_wifi_set_mode(WIFI_MODE_STA), "modo");
    return pronto;
}

void ligar(bool sim) {
    if (!pronto || sim == ligado_) return;
    if (!sim) {
        esp_now_deinit();
        esp_wifi_stop();
        ligado_ = false;
        return;
    }
    esp_now_peer_info_t todos = {};
    std::memcpy(todos.peer_addr, TODOS, 6);
    todos.channel = CANAL;
    todos.ifidx = WIFI_IF_STA;
    ligado_ = ok(esp_wifi_start(), "ligar") && ok(esp_wifi_set_ps(WIFI_PS_NONE), "escuta") &&
              ok(esp_wifi_set_channel(CANAL, WIFI_SECOND_CHAN_NONE), "canal") && ok(esp_now_init(), "esp-now") &&
              ok(esp_now_register_recv_cb(recebeu), "ouvir") && ok(esp_now_add_peer(&todos), "falar");
    if (!ligado_) esp_now_deinit(), esp_wifi_stop(), pronto = false;  // não fica tentando
}

bool ligado() { return ligado_; }

static void mandar(const uint8_t* b, size_t n) { (esp_now_send(TODOS, b, n) == ESP_OK ? mandou : falhou)++; }

void mandar(const encontros::Cartao& c) {
    uint8_t b[encontros::TAM_CARTAO];
    encontros::escrever(c, b);
    if (ligado_) mandar(b, sizeof(b));
}

void mandar(const encontros::Recado& r) {
    uint8_t b[encontros::TAM_RECADO];
    encontros::escrever(r, b);
    if (ligado_) mandar(b, sizeof(b));
}

void meu_cartao(const encontros::Cartao& c) {
    uint8_t b[encontros::TAM_CARTAO];
    encontros::escrever(c, b);
    portENTER_CRITICAL(&trava);
    std::memcpy(meu, b, sizeof(b));
    tenho_meu = true;
    portEXIT_CRITICAL(&trava);
}

float oi(const encontros::Cartao& c) {
    const int64_t t = esp_timer_get_time();
    ligar(true);
    if (!ligado_) return 0;
    uint8_t b[encontros::TAM_CARTAO];
    encontros::escrever(c, b, true);
    for (int i = 0; i < 2; i++) {  // duas vezes, para o caso de outra conversa atropelar a primeira
        mandar(b, sizeof(b));
        vTaskDelay(pdMS_TO_TICKS(15));
    }
    ois++;
    ligar(false);
    return float(esp_timer_get_time() - t) / 1000;
}

bool proximo(Chegou& c) { return fila && xQueueReceive(fila, &c, 0) == pdTRUE; }

Conta conta() { return {mandou, falhou, ouviu, estranhos, ois, respostas}; }

}  // namespace radio
