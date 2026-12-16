// Placa ws146c: Waveshare ESP32-S3-Touch-LCD-1.46C (tela redonda 412 x 412, SPD2010 por QSPI).
// Pinos da tabela "Internal Hardware Connection" do wiki da 1.46B (mesma família; o firmware de
// fábrica desta placa é a mesma demo: Display_SPD2010, PCM5101, PCF85063). O wiki da 1.46C dá 404.
//
// Etapa 8: tela (parte 1), touch da tela, microfone, alto-falante (PCM5101) e sensor de movimento
// QMI8658 (parte 2). I2C conferido na placa em 11/12/2026: 0x20 TCA9554, 0x51 PCF85063, 0x53 touch
// SPD2010, 0x6B QMI8658.
#include "placa.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <initializer_list>

#include "driver/gpio.h"
#include "driver/rtc_io.h"
#include <ctime>

#include "driver/i2c_master.h"
#include "driver/i2s_std.h"
#include "driver/spi_master.h"
#include "driver/usb_serial_jtag.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_spd2010.h"
#include "esp_lcd_touch_spd2010.h"
#include "esp_heap_caps.h"
#include "esp_timer.h"
#include "esp_log.h"
#include "esp_adc/adc_cali_scheme.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_attr.h"
#include "esp_sleep.h"
#include "esp_system.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "esp_private/periph_ctrl.h"
#include "hal/usb_serial_jtag_ll.h"

namespace placa {

namespace {

const char* TAG = "placa";

constexpr int LARGURA = 412;
constexpr int ALTURA = 412;

// Tela SPD2010 (QSPI)
constexpr gpio_num_t PINO_CS = GPIO_NUM_21;
constexpr gpio_num_t PINO_CLK = GPIO_NUM_40;
constexpr gpio_num_t PINO_D0 = GPIO_NUM_46;
constexpr gpio_num_t PINO_D1 = GPIO_NUM_45;
constexpr gpio_num_t PINO_D2 = GPIO_NUM_42;
constexpr gpio_num_t PINO_D3 = GPIO_NUM_41;
constexpr gpio_num_t PINO_LUZ = GPIO_NUM_5;
// TE da tela: um pulso a cada vez que ela começa a se redesenhar (64 por segundo; achado em
// 11/12/2026 contando pulsos nos pinos livres). O quadro só começa a ir para a tela no pulso.
constexpr gpio_num_t PINO_TE = GPIO_NUM_18;
constexpr gpio_num_t PINO_TRAVA_BATERIA = GPIO_NUM_7;  // SYS_EN: 1 = bateria continua ligada
constexpr gpio_num_t PINO_BOTAO_PWR = GPIO_NUM_6;      // o botão PWR, lido pelo chip
constexpr int VELOCIDADE_HZ = 40 * 1000 * 1000;  // o driver sugere 20 MHz; a demo da Waveshare usa mais
// O quadro fica na PSRAM, mas o DMA não lê de lá: com os dois núcleos desenhando, a PSRAM às vezes
// fica ocupada, o envio ficava sem dados no meio ("DMA TX underflow") e a tela travava. A tarefa
// "tela" copia o quadro em pedaços de LINHAS_POR_ENVIO linhas para dois buffers na RAM interna
// (enquanto um vai para a tela, o outro é enchido) e o DMA lê só deles.
constexpr int LINHAS_POR_ENVIO = 10;

// I2C (touch, QMI8658, PCF85063 e o expansor TCA9554 dividem o mesmo barramento)
constexpr gpio_num_t PINO_TOQUE_INT = GPIO_NUM_4;  // o touch avisa aqui; acorda do sono leve
constexpr gpio_num_t PINO_LED_SHIELD = GPIO_NUM_12;
constexpr gpio_num_t PINO_SDA = GPIO_NUM_11;
constexpr gpio_num_t PINO_SCL = GPIO_NUM_10;
constexpr uint16_t ENDERECO_EXPANSOR = 0x20;  // TCA9554: EXIO1 = reset do touch, EXIO2 = reset da tela
// Som: microfone (I2S 0, só recebe) WS 2, SCK 15, SD 39; PCM5101 (I2S 1, só envia) DIN 47,
// LRCK 38, BCK 48.
constexpr gpio_num_t PINO_MIC_WS = GPIO_NUM_2;
constexpr gpio_num_t PINO_MIC_SCK = GPIO_NUM_15;
constexpr gpio_num_t PINO_MIC_SD = GPIO_NUM_39;
constexpr gpio_num_t PINO_AMP_DIN = GPIO_NUM_47;
constexpr gpio_num_t PINO_AMP_LRCK = GPIO_NUM_38;
constexpr gpio_num_t PINO_AMP_BCK = GPIO_NUM_48;
// O microfone manda 24 bits no alto dos 32, no canal DIREITO (no esquerdo vem 0).
// Conferir com o comando `ouvidos` (sala quieta deve ficar em ~600-1400).
constexpr int DESLOCAMENTO_MIC = 11;  // medido em 11/12/2026: com 14, a sala ficava em ~87
// Sensor de movimento QMI8658 no mesmo I2C.
constexpr uint16_t ENDERECO_QMI = 0x6B;
constexpr float ACEL_POR_G = 4096.f;   // ±8 g
constexpr float GIRO_POR_GRAU = 64.f;  // ±512 graus/s

esp_lcd_panel_handle_t painel = nullptr;
esp_lcd_panel_io_handle_t io_tela = nullptr;
SemaphoreHandle_t envio_pronto = nullptr;   // a tarefa terminou de mandar o quadro
SemaphoreHandle_t comecar_envio = nullptr;  // há um quadro novo para mandar
SemaphoreHandle_t pedaco_livre = nullptr;
SemaphoreHandle_t pulso_te = nullptr;     // a tela começou a se redesenhar   // quantos dos 2 buffers internos estão livres
uint16_t* pedacos[2] = {nullptr, nullptr};
const uint16_t* quadro_a_enviar = nullptr;
int envio_y0 = 0, envio_altura = 0;
bool envio_pendente = false;
constexpr int CONFERE_S = 120;          // no sono dos 5%: de quanto em quanto tempo vê se carregou
RTC_DATA_ATTR bool conferindo = false;  // sobrevive ao sono
volatile bool cochilando = false;
char relato_cochilo[120] = "Sono leve: ainda nao dormiu";  // o USB some no cochilo: `leve` mostra depois
bool usb_solto = false;  // no cochilo, o computador deixa de ver o toy
SemaphoreHandle_t uso_mic = nullptr, uso_mov = nullptr;  // quem lê o som e o movimento os segura
volatile int desloca_x = 0, desloca_y = 0;
void (*avisar_desligar)() = nullptr;
volatile bool desligando = false;  // o PWR pediu para desligar: a tarefa da tela para de mandar
bool serial_usb = false;
i2c_master_bus_handle_t barramento = nullptr;
i2c_master_dev_handle_t expansor = nullptr;
i2c_master_dev_handle_t qmi = nullptr;
esp_lcd_touch_handle_t touch = nullptr;
i2s_chan_handle_t microfone = nullptr;
i2s_chan_handle_t alto_falante = nullptr;
bool alto_falante_ligado = false;

void iniciar_som() {
    i2s_chan_config_t mic_cfg = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_MASTER);
    mic_cfg.dma_desc_num = 6;
    mic_cfg.dma_frame_num = 160;
    ESP_ERROR_CHECK(i2s_new_channel(&mic_cfg, nullptr, &microfone));
    i2s_std_config_t mic = {};
    mic.clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(TAXA_MICROFONE);
    mic.slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_32BIT, I2S_SLOT_MODE_MONO);
    mic.slot_cfg.slot_mask = I2S_STD_SLOT_RIGHT;
    mic.gpio_cfg.mclk = I2S_GPIO_UNUSED;
    mic.gpio_cfg.bclk = PINO_MIC_SCK;
    mic.gpio_cfg.ws = PINO_MIC_WS;
    mic.gpio_cfg.dout = I2S_GPIO_UNUSED;
    mic.gpio_cfg.din = PINO_MIC_SD;
    ESP_ERROR_CHECK(i2s_channel_init_std_mode(microfone, &mic));
    ESP_ERROR_CHECK(i2s_channel_enable(microfone));

    i2s_chan_config_t amp_cfg = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_1, I2S_ROLE_MASTER);
    amp_cfg.dma_desc_num = 6;
    amp_cfg.dma_frame_num = 240;
    amp_cfg.auto_clear = true;
    ESP_ERROR_CHECK(i2s_new_channel(&amp_cfg, &alto_falante, nullptr));
    i2s_std_config_t amp = {};
    amp.clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(TAXA_ALTO_FALANTE);
    amp.slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_MONO);
    amp.slot_cfg.slot_mask = I2S_STD_SLOT_BOTH;
    amp.gpio_cfg.mclk = I2S_GPIO_UNUSED;
    amp.gpio_cfg.bclk = PINO_AMP_BCK;
    amp.gpio_cfg.ws = PINO_AMP_LRCK;
    amp.gpio_cfg.dout = PINO_AMP_DIN;
    amp.gpio_cfg.din = I2S_GPIO_UNUSED;
    ESP_ERROR_CHECK(i2s_channel_init_std_mode(alto_falante, &amp));
    ESP_LOGI(TAG, "Som ligado: microfone %d Hz, alto-falante %d Hz", TAXA_MICROFONE, TAXA_ALTO_FALANTE);
}

void iniciar_touch() {
    if (!barramento) return;
    esp_lcd_panel_io_handle_t io = nullptr;
    esp_lcd_panel_io_i2c_config_t io_cfg = {};
    io_cfg.dev_addr = ESP_LCD_TOUCH_IO_I2C_SPD2010_ADDRESS;
    io_cfg.control_phase_bytes = 1;
    io_cfg.dc_bit_offset = 0;
    io_cfg.lcd_cmd_bits = 0;
    io_cfg.flags.disable_control_phase = 1;
    io_cfg.scl_speed_hz = 100000;
    if (esp_lcd_new_panel_io_i2c(barramento, &io_cfg, &io) != ESP_OK) {
        ESP_LOGW(TAG, "Touch: nao deu para abrir o I2C");
        return;
    }
    esp_lcd_touch_config_t cfg = {};
    cfg.x_max = LARGURA;
    cfg.y_max = ALTURA;
    cfg.rst_gpio_num = GPIO_NUM_NC;  // o reset vem do expansor (EXIO1)
    cfg.int_gpio_num = GPIO_NUM_NC;  // lido a cada quadro, sem interrupção
    if (esp_lcd_touch_new_i2c_spd2010(io, &cfg, &touch) != ESP_OK) {
        ESP_LOGW(TAG, "Touch SPD2010 nao iniciou");
        touch = nullptr;
        return;
    }
    ESP_LOGI(TAG, "Touch SPD2010 ligado (I2C 0x%02X)", ESP_LCD_TOUCH_IO_I2C_SPD2010_ADDRESS);
}

bool ao_terminar_envio(esp_lcd_panel_io_handle_t, esp_lcd_panel_io_event_data_t*, void*) {
    BaseType_t acordar = pdFALSE;
    xSemaphoreGiveFromISR(pedaco_livre, &acordar);
    return acordar == pdTRUE;
}

// Botão PWR (medido em 11/12/2026: apertado = 0, solto = 1). Segurar SEGURAR_DESLIGAR_MS desliga:
// apaga a luz da tela e solta a trava da bateria; a placa apaga quando o dedo sai do botão (o
// próprio botão mantém a energia enquanto apertado). Na USB a placa continua ligada.
// Ao ligar pela bateria a pessoa já está segurando o PWR: só conta depois de soltar uma vez.
constexpr int SEGURAR_DESLIGAR_MS = 3000;
void tela_preta();
void comando_tela(uint8_t cmd);

void ligar_usb() {
    usb_serial_jtag_driver_config_t usb = {};
    usb.rx_buffer_size = 256;
    usb.tx_buffer_size = 256;
    serial_usb = usb_serial_jtag_driver_install(&usb) == ESP_OK;
}

void apagar_tela() {
    desligando = true;
    vTaskDelay(pdMS_TO_TICKS(100));  // o quadro que estava indo termina
    tela_preta();
    comando_tela(0x28);  // tela desligada
    comando_tela(0x10);  // dormir
    vTaskDelay(pdMS_TO_TICKS(150));
}

void tarefa_pwr(void*) {
    bool armado = false;  // já soltou o botão desde que ligou
    int apertado_ms = 0;
    while (true) {
        vTaskDelay(pdMS_TO_TICKS(20));
        const bool apertado = gpio_get_level(PINO_BOTAO_PWR) == 0;
        if (!apertado) {
            armado = true;
            apertado_ms = 0;
            continue;
        }
        if (!armado) continue;
        apertado_ms += 20;
        if (apertado_ms >= SEGURAR_DESLIGAR_MS) {
            ESP_LOGI(TAG, "Desligando (botao PWR segurado). Na USB a placa continua ligada.");
            gpio_set_level(PINO_LUZ, 0);
            // A tela dorme direito antes de cortar a energia (desligar de repente deixa a imagem
            // marcada no cristal): para de mandar quadros, tela preta, desliga e dorme.
            apagar_tela();
            if (avisar_desligar) avisar_desligar();
            gpio_set_level(PINO_TRAVA_BATERIA, 0);
            vTaskDelay(portMAX_DELAY);
        }
    }
}

void IRAM_ATTR ao_pulso_te(void*) {
    BaseType_t acordar = pdFALSE;
    xSemaphoreGiveFromISR(pulso_te, &acordar);
    if (acordar) portYIELD_FROM_ISR();
}

void comando_tela(uint8_t cmd) { esp_lcd_panel_io_tx_param(io_tela, (0x02 << 24) | (cmd << 8), nullptr, 0); }

// Pinta a tela inteira de preto (antes de acender a luz: senão aparece, apagado, o último quadro
// que ficou na memória da tela, como um fantasma do bichinho anterior).
void tela_preta() {
    std::memset(pedacos[0], 0, size_t(LARGURA) * LINHAS_POR_ENVIO * sizeof(uint16_t));
    const uint8_t janela[4] = {0, 0, (LARGURA - 1) >> 8, (LARGURA - 1) & 0xFF};
    esp_lcd_panel_io_tx_param(io_tela, (0x02 << 24) | (0x2A << 8), janela, 4);
    esp_lcd_panel_io_tx_param(io_tela, (0x02 << 24) | (0x2B << 8), janela, 4);
    for (int y = 0; y < ALTURA; y += LINHAS_POR_ENVIO) {
        const int n = ALTURA - y < LINHAS_POR_ENVIO ? ALTURA - y : LINHAS_POR_ENVIO;
        xSemaphoreTake(pedaco_livre, portMAX_DELAY);
        esp_lcd_panel_io_tx_color(io_tela, (0x32 << 24) | ((y == 0 ? 0x2C : 0x3C) << 8), pedacos[0],
                                  size_t(LARGURA) * n * sizeof(uint16_t));
    }
    for (int i = 0; i < 2; i++) xSemaphoreTake(pedaco_livre, portMAX_DELAY);
    xSemaphoreGive(pedaco_livre);
    xSemaphoreGive(pedaco_livre);
}

void tarefa_tela(void*) {
    while (true) {
        xSemaphoreTake(comecar_envio, portMAX_DELAY);
        if (desligando) {
            xSemaphoreGive(envio_pronto);
            vTaskDelay(portMAX_DELAY);
        }
        const int fim = envio_y0 + envio_altura;
        const bool inteiro = envio_altura == ALTURA;
        const int dx = inteiro ? desloca_x : 0, dy = inteiro ? desloca_y : 0;
        // Espera o começo de uma passada da tela. O envio (~17 ms) é um pouco mais lento que a
        // passada (~15,6 ms): a tela mostra o quadro velho inteiro nesta passada e o novo inteiro
        // na próxima, sem misturar os dois (o "fantasma" e o rasgo).
        xSemaphoreTake(pulso_te, 0);  // descarta um pulso velho
        xSemaphoreTake(pulso_te, pdMS_TO_TICKS(40));
        // A janela vai uma vez por quadro (CASET/RASET); depois o 1º pedaço com RAMWR (0x2C) e os
        // outros com "continuar escrevendo" (0x3C), emendados. Mandar a janela a cada pedaço
        // fazia a tarefa esperar o pedaço anterior acabar, gastando o núcleo 1 à toa.
        // No QSPI do SPD2010: comando = 0x02 << 24 | cmd << 8; cor = 0x32 << 24 | cmd << 8.
        const uint8_t col[4] = {0, 0, (LARGURA - 1) >> 8, (LARGURA - 1) & 0xFF};
        const uint8_t lin[4] = {uint8_t(envio_y0 >> 8), uint8_t(envio_y0 & 0xFF), uint8_t((fim - 1) >> 8),
                                uint8_t((fim - 1) & 0xFF)};
        esp_lcd_panel_io_tx_param(io_tela, (0x02 << 24) | (0x2A << 8), col, 4);
        esp_lcd_panel_io_tx_param(io_tela, (0x02 << 24) | (0x2B << 8), lin, 4);
        int qual = 0;
        for (int y = envio_y0; y < fim; y += LINHAS_POR_ENVIO, qual ^= 1) {
            const int n = fim - y < LINHAS_POR_ENVIO ? fim - y : LINHAS_POR_ENVIO;
            if (xSemaphoreTake(pedaco_livre, pdMS_TO_TICKS(200)) != pdTRUE) {
                ESP_LOGW(TAG, "A tela parou de receber");
                break;
            }
            if (!dx && !dy) {
                std::memcpy(pedacos[qual], quadro_a_enviar + size_t(y - envio_y0) * LARGURA,
                            size_t(LARGURA) * n * sizeof(uint16_t));
            } else {  // a borda que sobra repete o último ponto: fica fora do círculo
                for (int i = 0; i < n; i++) {
                    const int origem = y + i - dy;
                    const uint16_t* de = quadro_a_enviar +
                                         size_t(origem < 0 ? 0 : origem >= ALTURA ? ALTURA - 1 : origem) * LARGURA;
                    uint16_t* para = pedacos[qual] + i * LARGURA;
                    const int falta = dx < 0 ? -dx : dx;
                    std::memcpy(para + (dx > 0 ? dx : 0), de + (dx < 0 ? -dx : 0), size_t(LARGURA - falta) * 2);
                    for (int k = 0; k < falta; k++)
                        para[dx > 0 ? k : LARGURA - 1 - k] = dx > 0 ? de[0] : de[LARGURA - 1];
                }
            }
            const int cmd = (0x32 << 24) | ((y == envio_y0 ? 0x2C : 0x3C) << 8);
            if (esp_lcd_panel_io_tx_color(io_tela, cmd, pedacos[qual], size_t(LARGURA) * n * sizeof(uint16_t)) !=
                ESP_OK) {
                ESP_LOGW(TAG, "Pedaco perdido no envio para a tela");
                xSemaphoreGive(pedaco_livre);
            }
        }
        // espera os dois buffers voltarem (o último pedaço terminou) e devolve
        for (int i = 0; i < 2; i++) xSemaphoreTake(pedaco_livre, pdMS_TO_TICKS(200));
        xSemaphoreGive(pedaco_livre);
        xSemaphoreGive(pedaco_livre);
        xSemaphoreGive(envio_pronto);
    }
}

bool escrever_expansor(uint8_t reg, uint8_t valor) {
    const uint8_t b[2] = {reg, valor};
    return expansor && i2c_master_transmit(expansor, b, 2, 50) == ESP_OK;
}

void listar(char* texto, int max) {
    int n = 0;
    for (uint16_t e = 0x08; barramento && e < 0x78 && n < max - 8; e++)
        if (i2c_master_probe(barramento, e, 20) == ESP_OK) n += std::snprintf(texto + n, max - n, " 0x%02X", e);
    if (!n) std::snprintf(texto, max, " ninguem");
}

// Lê `n` bytes de um chip que pode não existir. O endereço responder não basta: quem chama confere
// a identidade.
bool ler_de(uint16_t endereco, uint8_t reg, uint8_t* b, int n) {
    if (i2c_master_probe(barramento, endereco, 10) != ESP_OK) return false;
    i2c_device_config_t dev = {};
    dev.dev_addr_length = I2C_ADDR_BIT_LEN_7;
    dev.device_address = endereco;
    dev.scl_speed_hz = 400000;
    i2c_master_dev_handle_t d = nullptr;
    if (i2c_master_bus_add_device(barramento, &dev, &d) != ESP_OK) return false;
    const bool ok = i2c_master_transmit_receive(d, &reg, 1, b, n, 20) == ESP_OK;
    i2c_master_bus_rm_device(d);
    return ok;
}

Shield achado;
void procurar_shield() {
    const int64_t t = esp_timer_get_time();
    uint8_t b[2] = {};
    achado.luz = ler_de(0x60, 0x0C, b, 2) && b[0] == 0x86 && b[1] == 0x01;
    achado.vibra = ler_de(0x5A, 0x00, b, 1) && (b[0] >> 5) == 7;
    gpio_reset_pin(PINO_LED_SHIELD);  // sem shield, o pino do LED fica parado em 0
    gpio_set_direction(PINO_LED_SHIELD, GPIO_MODE_OUTPUT);
    gpio_set_level(PINO_LED_SHIELD, 0);
    ESP_LOGI(TAG, "Shield: %s (procurou em %.1f ms)",
             achado.luz && achado.vibra ? "VCNL4040 e DRV2605L" : achado.luz ? "VCNL4040" : achado.vibra ? "DRV2605L" : "nenhum",
             (esp_timer_get_time() - t) / 1000.f);
}

// Liga o I2C, diz quem respondeu (para conferir os endereços desta placa) e acha o expansor.
void iniciar_i2c() {
    i2c_master_bus_config_t bus = {};
    bus.i2c_port = -1;
    bus.sda_io_num = PINO_SDA;
    bus.scl_io_num = PINO_SCL;
    bus.clk_source = I2C_CLK_SRC_DEFAULT;
    bus.glitch_ignore_cnt = 7;
    bus.flags.enable_internal_pullup = 1;
    if (i2c_new_master_bus(&bus, &barramento) != ESP_OK) {
        ESP_LOGW(TAG, "I2C nao iniciou");
        return;
    }
    char lista[160];
    listar(lista, sizeof(lista));
    ESP_LOGI(TAG, "I2C (SDA %d, SCL %d) respondeu:%s", PINO_SDA, PINO_SCL, lista);
    procurar_shield();
    if (i2c_master_probe(barramento, ENDERECO_EXPANSOR, 20) != ESP_OK) {
        ESP_LOGW(TAG, "Expansor TCA9554 nao respondeu em 0x%02X: sem reset da tela", ENDERECO_EXPANSOR);
        return;
    }
    i2c_device_config_t dev = {};
    dev.dev_addr_length = I2C_ADDR_BIT_LEN_7;
    dev.device_address = ENDERECO_EXPANSOR;
    dev.scl_speed_hz = 400000;
    i2c_master_bus_add_device(barramento, &dev, &expansor);
}

// Reset da tela e do touch pelo expansor (EXIO1 = bit 0, EXIO2 = bit 1).
void reset_pelo_expansor() {
    if (!expansor) return;
    escrever_expansor(0x01, 0x00);  // saídas em 0 (reset ativo)
    escrever_expansor(0x03, 0xFC);  // EXIO1 e EXIO2 como saída; o resto entrada
    vTaskDelay(pdMS_TO_TICKS(20));
    escrever_expansor(0x01, 0x03);  // solta os dois resets
    vTaskDelay(pdMS_TO_TICKS(120));
}

}  // namespace

int largura() { return LARGURA; }
int altura() { return ALTURA; }

void iniciar() {
    // Trava da bateria (SYS_EN, GPIO 7): o botão PWR só liga a bateria enquanto está apertado;
    // o chip precisa segurar este pino em 1 logo ao ligar, senão a placa apaga ao soltar o botão.
    // Fonte: FAQ da Waveshare (1.46). Na USB não faz diferença.
    if (esp_reset_reason() == ESP_RST_DEEPSLEEP) {
        const uint64_t quem = esp_sleep_get_ext1_wakeup_status();
        ESP_LOGI(TAG, "Acordou com %s", quem ? "o botao PWR" : "o tempo");
    }
    rtc_gpio_deinit(PINO_BOTAO_PWR);
    gpio_deep_sleep_hold_dis();  // os pinos presos durante o sono
    gpio_hold_dis(PINO_TRAVA_BATERIA);
    gpio_hold_dis(PINO_LUZ);
    gpio_reset_pin(PINO_TRAVA_BATERIA);
    gpio_set_direction(PINO_TRAVA_BATERIA, GPIO_MODE_OUTPUT);
    gpio_set_level(PINO_TRAVA_BATERIA, 1);
    gpio_config_t pwr = {};
    pwr.pin_bit_mask = 1ULL << PINO_BOTAO_PWR;
    pwr.mode = GPIO_MODE_INPUT;
    ESP_ERROR_CHECK(gpio_config(&pwr));
    xTaskCreatePinnedToCore(tarefa_pwr, "pwr", 4096, nullptr, 2, nullptr, 0);

    uso_mic = xSemaphoreCreateMutex();
    uso_mov = xSemaphoreCreateMutex();
    envio_pronto = xSemaphoreCreateBinary();
    comecar_envio = xSemaphoreCreateBinary();
    pedaco_livre = xSemaphoreCreateCounting(2, 2);
    pulso_te = xSemaphoreCreateBinary();
    for (auto& p : pedacos)
        p = static_cast<uint16_t*>(heap_caps_malloc(size_t(LARGURA) * LINHAS_POR_ENVIO * sizeof(uint16_t),
                                                   MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL));

    gpio_config_t luz = {};
    luz.pin_bit_mask = 1ULL << PINO_LUZ;
    luz.mode = GPIO_MODE_OUTPUT;
    ESP_ERROR_CHECK(gpio_config(&luz));
    gpio_set_level(PINO_LUZ, 0);

    gpio_config_t boot = {};
    boot.pin_bit_mask = 1ULL << GPIO_NUM_0;
    boot.mode = GPIO_MODE_INPUT;
    boot.pull_up_en = GPIO_PULLUP_ENABLE;
    ESP_ERROR_CHECK(gpio_config(&boot));

    iniciar_i2c();
    reset_pelo_expansor();
    iniciar_som();

    spi_bus_config_t bus = {};
    bus.sclk_io_num = PINO_CLK;
    bus.data0_io_num = PINO_D0;
    bus.data1_io_num = PINO_D1;
    bus.data2_io_num = PINO_D2;
    bus.data3_io_num = PINO_D3;
    bus.max_transfer_sz = LARGURA * LINHAS_POR_ENVIO * sizeof(uint16_t);
    ESP_ERROR_CHECK(spi_bus_initialize(SPI2_HOST, &bus, SPI_DMA_CH_AUTO));

    esp_lcd_panel_io_handle_t io = nullptr;
    esp_lcd_panel_io_spi_config_t io_cfg = {};
    io_cfg.cs_gpio_num = PINO_CS;
    io_cfg.dc_gpio_num = GPIO_NUM_NC;
    io_cfg.spi_mode = 3;
    io_cfg.pclk_hz = VELOCIDADE_HZ;
    io_cfg.trans_queue_depth = 4;  // poucos pedaços na fila de cada vez (2 buffers)
    io_cfg.on_color_trans_done = ao_terminar_envio;
    io_cfg.lcd_cmd_bits = 32;
    io_cfg.lcd_param_bits = 8;
    io_cfg.flags.quad_mode = 1;

    ESP_ERROR_CHECK(esp_lcd_new_panel_io_spi((esp_lcd_spi_bus_handle_t)SPI2_HOST, &io_cfg, &io));
    io_tela = io;

    spd2010_vendor_config_t vendor = {};
    vendor.flags.use_qspi_interface = 1;
    esp_lcd_panel_dev_config_t cfg = {};
    cfg.reset_gpio_num = GPIO_NUM_NC;  // o reset vem do expansor
    cfg.rgb_ele_order = LCD_RGB_ELEMENT_ORDER_RGB;
    cfg.bits_per_pixel = 16;
    cfg.vendor_config = &vendor;
    ESP_ERROR_CHECK(esp_lcd_new_panel_spd2010(io, &cfg, &painel));
    ESP_ERROR_CHECK(esp_lcd_panel_reset(painel));
    ESP_ERROR_CHECK(esp_lcd_panel_init(painel));
    ESP_ERROR_CHECK(esp_lcd_panel_disp_on_off(painel, true));

    tela_preta();  // limpa o que ficou na memória da tela antes de acender a luz
    gpio_set_level(PINO_LUZ, 1);
    ESP_LOGI(TAG, "Tela SPD2010 %dx%d ligada (QSPI %d MHz)", LARGURA, ALTURA, VELOCIDADE_HZ / 1000000);

    iniciar_touch();
    gpio_config_t te = {};
    te.pin_bit_mask = 1ULL << PINO_TE;
    te.mode = GPIO_MODE_INPUT;
    te.intr_type = GPIO_INTR_POSEDGE;
    ESP_ERROR_CHECK(gpio_config(&te));
    gpio_install_isr_service(0);
    ESP_ERROR_CHECK(gpio_isr_handler_add(PINO_TE, ao_pulso_te, nullptr));
    xTaskCreatePinnedToCore(tarefa_tela, "tela", 4096, nullptr, 10, nullptr, 1);

    ligar_usb();
}

void esperar_envio() {
    if (envio_pendente) {
        // com limite: se um envio falhou no meio, não trava o toy para sempre
        if (xSemaphoreTake(envio_pronto, pdMS_TO_TICKS(200)) != pdTRUE) ESP_LOGW(TAG, "A tela demorou para receber");
        envio_pendente = false;
    }
}

void enviar_quadro(const uint16_t* pixels) {
    enviar_faixa(0, ALTURA, pixels);
    esperar_envio();
}

void enviar_faixa(int y0, int altura, const uint16_t* pixels) {
    esperar_envio();
    quadro_a_enviar = pixels;
    envio_y0 = y0;
    envio_altura = altura;
    envio_pendente = true;
    xSemaphoreGive(comecar_envio);
}

void deslocar(int dx, int dy) {
    desloca_x = dx;
    desloca_y = dy;
}
// GPIO 8 = ADC1, canal 7, com um divisor por 3. Pino e correção do exemplo da Waveshare
// (BAT_Driver.c da 1.46).
float bateria_volts() {
    constexpr adc_channel_t CANAL = ADC_CHANNEL_7;
    static adc_oneshot_unit_handle_t adc = nullptr;
    static adc_cali_handle_t cali = nullptr;
    static bool tentou = false;
    if (!tentou) {
        tentou = true;
        adc_oneshot_unit_init_cfg_t u = {};
        u.unit_id = ADC_UNIT_1;
        adc_oneshot_chan_cfg_t c = {};
        c.atten = ADC_ATTEN_DB_12;
        c.bitwidth = ADC_BITWIDTH_DEFAULT;
        adc_cali_curve_fitting_config_t k = {};
        k.unit_id = ADC_UNIT_1;
        k.chan = CANAL;
        k.atten = ADC_ATTEN_DB_12;
        k.bitwidth = ADC_BITWIDTH_DEFAULT;
        if (adc_oneshot_new_unit(&u, &adc) != ESP_OK || adc_oneshot_config_channel(adc, CANAL, &c) != ESP_OK ||
            adc_cali_create_scheme_curve_fitting(&k, &cali) != ESP_OK) {
            ESP_LOGW(TAG, "Bateria: nao deu para medir");
            cali = nullptr;
        }
    }
    if (!cali) return 0;
    int soma = 0, n = 0;
    for (int i = 0, bruto, mv; i < 16; i++)
        if (adc_oneshot_read(adc, CANAL, &bruto) == ESP_OK && adc_cali_raw_to_voltage(cali, bruto, &mv) == ESP_OK) soma += mv, n++;
    return n ? soma * 3.f / 1000 / n / .990476f : 0;
}
bool no_computador() { return usb_serial_jtag_is_connected(); }
bool acordou_do_sono() { return esp_reset_reason() == ESP_RST_DEEPSLEEP; }

const Shield& shield() { return achado; }
const char* ultimo_cochilo() { return relato_cochilo; }
void listar_i2c(char* texto, int max) { listar(texto, max); }
void ao_desligar(void (*avisar)()) { avisar_desligar = avisar; }

bool so_conferindo() {
    return esp_reset_reason() == ESP_RST_DEEPSLEEP && conferindo && !esp_sleep_get_ext1_wakeup_status();
}

// Aparecer e sumir a cada olhada do cochilo emperra a conversa com o computador, e ele nem percebe
// que o toy sumiu. Aqui os dois fios vão a 0, como se tirassem o cabo, até a tela acender (luz()).
void soltar_usb() {
    if (usb_solto) return;
    usb_solto = true;
    usb_serial_jtag_pull_override_vals_t fora = {};
    fora.dp_pd = fora.dm_pd = true;
    usb_serial_jtag_ll_phy_enable_pull_override(&fora);
    vTaskDelay(pdMS_TO_TICKS(100));
    usb_serial_jtag_ll_phy_enable_pad(false);
}

// O toque morre quando a imagem desliga (0x28), medido em 15/12/2026. Por isso o cochilo mantém a tela
// ligada, preta e sem luz: o touch avisa no GPIO 4. Sem dedo ele também avisa, umas 2 vezes por
// segundo; aí o chip lê, vê que não há ninguém e volta a dormir.
bool cochilar(int max_s, bool com_toque) {
    static int vezes = 0;
    static int64_t dormiu = 0, total = 0;
    if (!usb_solto) vezes = 0, dormiu = total = 0;  // a tela acendeu desde o último: conta de novo
    esperar_envio();
    cochilando = true;  // o microfone e o movimento esperam: ninguém usa o I2C nem o som no meio
    xSemaphoreTake(uso_mic, portMAX_DELAY);
    xSemaphoreTake(uso_mov, portMAX_DELAY);
    i2s_channel_disable(microfone);
    soltar_usb();
    gpio_set_direction(PINO_TOQUE_INT, GPIO_MODE_INPUT);
    gpio_set_pull_mode(PINO_TOQUE_INT, GPIO_PULLUP_ONLY);
    for (const gpio_num_t p : {PINO_LUZ, PINO_TRAVA_BATERIA}) gpio_hold_en(p);
    for (const gpio_num_t p : {PINO_CS, PINO_CLK, PINO_D0, PINO_D1, PINO_D2, PINO_D3, PINO_SDA, PINO_SCL, PINO_LED_SHIELD})
        gpio_sleep_sel_dis(p);  // no sono, continuam como estão
    for (const gpio_num_t p : {PINO_BOTAO_PWR, GPIO_NUM_0}) gpio_wakeup_enable(p, GPIO_INTR_LOW_LEVEL);
    esp_sleep_enable_gpio_wakeup();
    const auto botao = [] { return !gpio_get_level(PINO_BOTAO_PWR) || !gpio_get_level(GPIO_NUM_0); };
    const int64_t ini = esp_timer_get_time(), fim = ini + int64_t(max_s) * 1000000;
    bool acordaram = false;
    char quem[40] = "ninguem tocou";
    while (true) {
        bool preso = false;
        if (com_toque) {
            for (int i = 0; i < 4 && !acordaram && (preso = !gpio_get_level(PINO_TOQUE_INT)); i++) {
                int x, y;
                acordaram = toque(x, y);
                if (acordaram) std::snprintf(quem, sizeof(quem), "um dedo em %d, %d", x, y);
                vTaskDelay(pdMS_TO_TICKS(26));
            }
            if (preso) gpio_wakeup_disable(PINO_TOQUE_INT);
            else gpio_wakeup_enable(PINO_TOQUE_INT, GPIO_INTR_LOW_LEVEL);
        }
        if (!acordaram && (acordaram = botao()))
            std::snprintf(quem, sizeof(quem), "o botao %s", gpio_get_level(GPIO_NUM_0) ? "PWR" : "BOOT");
        if (acordaram) break;
        int64_t falta = fim - esp_timer_get_time();
        if (falta < 1000) break;
        if (preso && falta > 150000) falta = 150000;  // o aviso não sossega: olha de tempos em tempos
        esp_sleep_enable_timer_wakeup(uint64_t(falta));
        const int64_t t = esp_timer_get_time();
        if (esp_light_sleep_start() != ESP_OK) vTaskDelay(1);
        dormiu += esp_timer_get_time() - t;
        vezes++;
    }
    esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_ALL);
    for (const gpio_num_t p : {PINO_TOQUE_INT, PINO_BOTAO_PWR, GPIO_NUM_0}) {
        gpio_wakeup_disable(p);
        gpio_set_intr_type(p, GPIO_INTR_DISABLE);
    }
    for (const gpio_num_t p : {PINO_LUZ, PINO_TRAVA_BATERIA}) gpio_hold_dis(p);
    i2s_channel_enable(microfone);
    cochilando = false;
    xSemaphoreGive(uso_mov);
    xSemaphoreGive(uso_mic);
    total += esp_timer_get_time() - ini;
    std::snprintf(relato_cochilo, sizeof(relato_cochilo), "Sono leve: dormiu %.1f de %.1f s, abriu o olho %d vezes; %s", dormiu / 1e6, total / 1e6, vezes,
                  quem);
    return acordaram;
}

void dormir(int segundos) {
    conferindo = segundos <= 0;
    if (io_tela) {
        gpio_set_level(PINO_LUZ, 0);
        apagar_tela();
        ESP_LOGI(TAG, "Dormindo: acorda com o PWR%s", conferindo ? " ou com o carregador" : " ou com o tempo");
        vTaskDelay(pdMS_TO_TICKS(200));  // a mensagem sai antes de o USB cair
    }
    gpio_hold_en(PINO_LUZ);
    gpio_hold_en(PINO_TRAVA_BATERIA);  // sem isto, na bateria, dormir vira desligar
    gpio_deep_sleep_hold_en();
    esp_sleep_enable_timer_wakeup(uint64_t(conferindo ? CONFERE_S : segundos) * 1000000);
    // O resistor que segura o pino em 1 precisa continuar ligado durante o sono.
    rtc_gpio_init(PINO_BOTAO_PWR);
    rtc_gpio_set_direction(PINO_BOTAO_PWR, RTC_GPIO_MODE_INPUT_ONLY);
    rtc_gpio_pulldown_dis(PINO_BOTAO_PWR);
    rtc_gpio_pullup_en(PINO_BOTAO_PWR);
    esp_sleep_pd_config(ESP_PD_DOMAIN_RTC_PERIPH, ESP_PD_OPTION_ON);
    esp_sleep_enable_ext1_wakeup(1ULL << PINO_BOTAO_PWR, ESP_EXT1_WAKEUP_ANY_LOW);
    esp_deep_sleep_start();
}

void luz(bool acesa) {
    gpio_set_level(PINO_LUZ, acesa ? 1 : 0);
    if (!acesa || !usb_solto) return;
    // Depois do sono leve o USB do chip não responde mais: recomeça do zero, como ao ligar.
    if (serial_usb) usb_serial_jtag_driver_uninstall();
    PERIPH_RCC_ATOMIC() {
        usb_serial_jtag_ll_enable_bus_clock(true);
        usb_serial_jtag_ll_reset_register();
    }
    usb_serial_jtag_ll_phy_disable_pull_override();
    usb_serial_jtag_ll_phy_enable_pad(true);
    ligar_usb();
    usb_solto = false;
}

bool botao_boot() { return gpio_get_level(GPIO_NUM_0) == 0; }

// Toque: o dedo em qualquer ponto da tela. O touch é lido no máximo a cada 25 ms (o I2C é
// dividido com o sensor de movimento); entre leituras vale a última.
bool toque(int& x, int& y) {
    static bool ultimo = false;
    static int ux = 0, uy = 0;
    static int64_t lido_em = 0;
    x = ux, y = uy;
    if (!touch) return false;
    const int64_t agora = esp_timer_get_time();
    if (agora - lido_em < 25000) return ultimo;
    lido_em = agora;
    if (esp_lcd_touch_read_data(touch) != ESP_OK) return ultimo;
    esp_lcd_touch_point_data_t p[1];
    uint8_t n = 0;
    esp_lcd_touch_get_data(touch, p, &n, 1);
    ultimo = n > 0;
    if (ultimo) ux = x = p[0].x, uy = y = p[0].y;
    return ultimo;
}

int ler_microfone(int16_t* destino, int n) {
    static int32_t bruto[256];
    int feitas = 0;
    while (feitas < n) {
        const int pedir = n - feitas < 256 ? n - feitas : 256;
        size_t lidos = 0;
        while (cochilando) vTaskDelay(pdMS_TO_TICKS(10));
        xSemaphoreTake(uso_mic, portMAX_DELAY);
        const esp_err_t e = i2s_channel_read(microfone, bruto, pedir * sizeof(int32_t), &lidos, portMAX_DELAY);
        xSemaphoreGive(uso_mic);
        if (e != ESP_OK) break;
        const int k = int(lidos / sizeof(int32_t));
        for (int i = 0; i < k; i++) {
            int32_t v = bruto[i] >> DESLOCAMENTO_MIC;
            destino[feitas + i] = int16_t(v > 32767 ? 32767 : (v < -32768 ? -32768 : v));
        }
        feitas += k;
        if (k == 0) break;
    }
    return feitas;
}

void tocar(const int16_t* amostras, int n) {
    if (!alto_falante_ligado) {
        static const int16_t zeros[240] = {};
        size_t z = 0;
        while (i2s_channel_preload_data(alto_falante, zeros, sizeof(zeros), &z) == ESP_OK && z == sizeof(zeros)) {
        }
        ESP_ERROR_CHECK(i2s_channel_enable(alto_falante));
        alto_falante_ligado = true;
    }
    size_t escritos = 0;
    i2s_channel_write(alto_falante, amostras, n * sizeof(int16_t), &escritos, portMAX_DELAY);
}

void parar_som() {
    if (!alto_falante_ligado) return;
    i2s_channel_disable(alto_falante);
    alto_falante_ligado = false;
}

namespace {
bool escrever_qmi(uint8_t reg, uint8_t valor) {
    const uint8_t b[2] = {reg, valor};
    return i2c_master_transmit(qmi, b, 2, 20) == ESP_OK;
}

bool conta_passos = false;

// Um comando do sensor (CTRL9): manda, espera o aviso de pronto, confirma e espera o aviso sumir.
bool comando_qmi(uint8_t comando) {
    const auto esperar = [](bool pronto) {
        for (int i = 0; i < 20; i++) {
            uint8_t reg = 0x2D, v = 0;
            if (i2c_master_transmit_receive(qmi, &reg, 1, &v, 1, 20) == ESP_OK && bool(v & 0x80) == pronto) return true;
            vTaskDelay(pdMS_TO_TICKS(2));
        }
        return false;
    };
    return escrever_qmi(0x0A, comando) && esperar(true) && escrever_qmi(0x0A, 0x00) && esperar(false);
}

// O contador de passos do sensor, com ele ainda parado. Os tempos são em leituras (umas 120 por segundo).
bool ligar_passos() {
    const auto mandar = [](std::initializer_list<uint8_t> v) {
        uint8_t reg = 0x0B;  // CAL1_L a CAL4_H
        bool ok = true;
        for (uint8_t x : v) ok &= escrever_qmi(reg++, x);
        return ok && comando_qmi(0x0D);
    };
    constexpr uint16_t JANELA = 96, PICO_A_PICO = 200, PICO = 100;  // leituras, mg, mg
    constexpr uint16_t MAIS_LENTO = 240;                            // 2 s entre dois passos
    constexpr uint8_t MAIS_RAPIDO = 32, SEGUIDOS = 8, AVISA_A_CADA = 1;
    return escrever_qmi(0x09, 0x80) &&  // o aviso de pronto vem no registrador, não num pino
           mandar({JANELA & 255, JANELA >> 8, PICO_A_PICO & 255, PICO_A_PICO >> 8, PICO & 255, PICO >> 8, 0x02, 0x01}) &&
           mandar({MAIS_LENTO & 255, MAIS_LENTO >> 8, MAIS_RAPIDO, SEGUIDOS, 0, AVISA_A_CADA, 0x02, 0x02});
}
}  // namespace

// QMI8658: ±8 g e ±512 graus/s, 125 leituras por segundo, filtro passa-baixa ligado.
bool iniciar_movimento() {
    if (!barramento) return false;
    i2c_device_config_t dev = {};
    dev.dev_addr_length = I2C_ADDR_BIT_LEN_7;
    dev.device_address = ENDERECO_QMI;
    dev.scl_speed_hz = 400000;
    if (i2c_master_bus_add_device(barramento, &dev, &qmi) != ESP_OK) return false;
    uint8_t reg = 0x00, quem = 0;  // WHO_AM_I = 0x05
    i2c_master_transmit_receive(qmi, &reg, 1, &quem, 1, 20);
    escrever_qmi(0x60, 0xB0);  // reinicia
    vTaskDelay(pdMS_TO_TICKS(20));
    bool ok = escrever_qmi(0x02, 0x40);  // endereço sobe sozinho na leitura, little-endian
    ok &= escrever_qmi(0x03, 0x26);      // acelerômetro ±8 g, 125 Hz
    ok &= escrever_qmi(0x04, 0x56);      // giroscópio ±512 graus/s, 125 Hz
    ok &= escrever_qmi(0x06, 0x55);      // filtro passa-baixa nos dois
    conta_passos = ligar_passos();
    ok &= escrever_qmi(0x08, 0x03);      // liga acelerômetro e giroscópio
    conta_passos = conta_passos && escrever_qmi(0x09, 0x90);
    vTaskDelay(pdMS_TO_TICKS(30));
    ESP_LOGI(TAG, "Movimento: QMI8658 em 0x%02X (quem sou eu = 0x%02X)%s", ENDERECO_QMI, quem,
             ok && quem == 0x05 ? "" : " - resposta estranha");
    if (!conta_passos) ESP_LOGW(TAG, "O sensor nao aceitou contar passos: o programa conta, so acordado");
    return ok;
}

bool ler_passos(uint32_t& total) {
    if (!conta_passos) return false;
    uint8_t reg = 0x5A, b[3];
    xSemaphoreTake(uso_mov, portMAX_DELAY);
    const esp_err_t e = i2c_master_transmit_receive(qmi, &reg, 1, b, 3, 20);
    xSemaphoreGive(uso_mov);
    if (e != ESP_OK) return false;
    total = uint32_t(b[0]) | uint32_t(b[1]) << 8 | uint32_t(b[2]) << 16;
    return true;
}

bool ler_movimento(float acel[3], float giro[3]) {
    if (!qmi) return false;
    uint8_t reg = 0x35, b[12];  // AX_L ... GZ_H
    while (cochilando) vTaskDelay(pdMS_TO_TICKS(10));
    xSemaphoreTake(uso_mov, portMAX_DELAY);
    const esp_err_t e = i2c_master_transmit_receive(qmi, &reg, 1, b, 12, 20);
    xSemaphoreGive(uso_mov);
    if (e != ESP_OK) return false;
    bool tudo_zero = true;
    for (uint8_t x : b) tudo_zero &= x == 0;
    if (tudo_zero) return false;
    for (int k = 0; k < 3; k++) {
        acel[k] = int16_t(b[2 * k] | (b[2 * k + 1] << 8)) / ACEL_POR_G;
        giro[k] = int16_t(b[6 + 2 * k] | (b[6 + 2 * k + 1] << 8)) / GIRO_POR_GRAU;
    }
    return true;
}

// Relógio PCF85063 (I2C 0x51): guarda ano, mês, dia e hora em BCD, sempre em UTC.
namespace {
i2c_master_dev_handle_t abrir_rtc() {
    static i2c_master_dev_handle_t rtc = nullptr;
    if (rtc || !barramento) return rtc;
    i2c_device_config_t dev = {};
    dev.dev_addr_length = I2C_ADDR_BIT_LEN_7;
    dev.device_address = 0x51;
    dev.scl_speed_hz = 400000;
    if (i2c_master_bus_add_device(barramento, &dev, &rtc) != ESP_OK) rtc = nullptr;
    return rtc;
}
int de_bcd(uint8_t v) { return (v >> 4) * 10 + (v & 15); }
uint8_t em_bcd(int v) { return uint8_t(v / 10 << 4 | v % 10); }
// Dias desde 01/01/1970 (calendário gregoriano).
int64_t dias_unix(int a, int m, int d) {
    a -= m <= 2;
    const int era = a / 400, ae = a - era * 400;
    const int da = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
    return int64_t(era) * 146097 + ae * 365 + ae / 4 - ae / 100 + da - 719468;
}
}  // namespace

bool ler_hora(uint32_t& utc) {
    const auto rtc = abrir_rtc();
    uint8_t reg = 0x04, b[7];  // segundos, minutos, horas, dia, dia da semana, mês, ano
    esp_err_t e = ESP_FAIL;
    for (int i = 0; rtc && i < 3 && (e = i2c_master_transmit_receive(rtc, &reg, 1, b, 7, 20)) != ESP_OK; i++)
        vTaskDelay(pdMS_TO_TICKS(10));
    if (e != ESP_OK) {
        ESP_LOGW(TAG, "Relogio: o chip nao respondeu");
        return false;
    }
    if (b[0] & 0x80) {  // a hora não vale
        ESP_LOGW(TAG, "Relogio: o chip ficou sem energia e parou (20%02x-%02x-%02x %02x:%02x:%02x)", b[6], b[5] & 0x1F,
                 b[3] & 0x3F, b[2] & 0x3F, b[1] & 0x7F, b[0] & 0x7F);
        return false;
    }
    const int s = de_bcd(b[0] & 0x7F), mi = de_bcd(b[1] & 0x7F), h = de_bcd(b[2] & 0x3F);
    const int d = de_bcd(b[3] & 0x3F), me = de_bcd(b[5] & 0x1F), a = 2000 + de_bcd(b[6]);
    if (s > 59 || mi > 59 || h > 23 || d < 1 || d > 31 || me < 1 || me > 12) return false;
    utc = uint32_t(dias_unix(a, me, d) * 86400 + h * 3600 + mi * 60 + s);
    return true;
}

bool acertar_hora(uint32_t utc) {
    const auto rtc = abrir_rtc();
    if (!rtc) return false;
    const time_t t = time_t(utc);
    tm d;
    gmtime_r(&t, &d);
    if (d.tm_year < 100 || d.tm_year > 199) return false;
    const uint8_t parar[2] = {0x00, 0x21}, andar[2] = {0x00, 0x01};  // 24 h, cristal de 12,5 pF
    const uint8_t b[8] = {0x04, em_bcd(d.tm_sec), em_bcd(d.tm_min), em_bcd(d.tm_hour), em_bcd(d.tm_mday),
                          uint8_t(d.tm_wday), em_bcd(d.tm_mon + 1), em_bcd(d.tm_year - 100)};
    const bool ok = i2c_master_transmit(rtc, parar, 2, 20) == ESP_OK && i2c_master_transmit(rtc, b, 8, 20) == ESP_OK;
    return i2c_master_transmit(rtc, andar, 2, 20) == ESP_OK && ok;
}

int ler_serial(char* destino, int max) {
    if (!serial_usb) return 0;
    const int r = usb_serial_jtag_read_bytes(destino, max, 0);
    return r > 0 ? r : 0;
}

}  // namespace placa
