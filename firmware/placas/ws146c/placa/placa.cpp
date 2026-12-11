// Placa ws146c: Waveshare ESP32-S3-Touch-LCD-1.46C (tela redonda 412 x 412, SPD2010 por QSPI).
// Pinos da tabela "Internal Hardware Connection" do wiki da 1.46B (mesma família; o firmware de
// fábrica desta placa é a mesma demo: Display_SPD2010, PCM5101, PCF85063). O wiki da 1.46C dá 404.
//
// Etapa 8, parte 1: tela, BOOT e serial. Ainda não ligados (devolvem "sem nada"): touch da tela
// (SPD2010, I2C), microfone, alto-falante (PCM5101) e sensor de movimento (QMI8658).
#include "placa.h"

#include <cstdio>
#include <cstring>

#include "driver/gpio.h"
#include "driver/i2c_master.h"
#include "driver/spi_master.h"
#include "driver/usb_serial_jtag.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_spd2010.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"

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
constexpr int VELOCIDADE_HZ = 20 * 1000 * 1000;  // o driver sugere 20 MHz; a demo da Waveshare usa mais
constexpr int LINHAS_POR_ENVIO = 40;             // pedaço de cada envio por DMA (o driver divide o quadro)

// I2C (touch, QMI8658, PCF85063 e o expansor TCA9554 dividem o mesmo barramento)
constexpr gpio_num_t PINO_SDA = GPIO_NUM_11;
constexpr gpio_num_t PINO_SCL = GPIO_NUM_10;
constexpr uint16_t ENDERECO_EXPANSOR = 0x20;  // TCA9554: EXIO1 = reset do touch, EXIO2 = reset da tela
// Pinos de entrada e saída (I2S, toque) ficam para a parte 2: microfone WS 2, SCK 15, SD 39;
// PCM5101 DIN 47, LRCK 38, BCK 48; touch INT 4.

esp_lcd_panel_handle_t painel = nullptr;
SemaphoreHandle_t envio_pronto = nullptr;
bool envio_pendente = false;
bool serial_usb = false;
i2c_master_bus_handle_t barramento = nullptr;
i2c_master_dev_handle_t expansor = nullptr;

bool ao_terminar_envio(esp_lcd_panel_io_handle_t, esp_lcd_panel_io_event_data_t*, void*) {
    BaseType_t acordar = pdFALSE;
    xSemaphoreGiveFromISR(envio_pronto, &acordar);
    return acordar == pdTRUE;
}

bool escrever_expansor(uint8_t reg, uint8_t valor) {
    const uint8_t b[2] = {reg, valor};
    return expansor && i2c_master_transmit(expansor, b, 2, 50) == ESP_OK;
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
    int n = 0;
    lista[0] = 0;
    for (uint16_t e = 0x08; e < 0x78; e++)
        if (i2c_master_probe(barramento, e, 20) == ESP_OK && n < int(sizeof(lista)) - 8)
            n += std::snprintf(lista + n, sizeof(lista) - n, " 0x%02X", e);
    ESP_LOGI(TAG, "I2C (SDA %d, SCL %d) respondeu:%s", PINO_SDA, PINO_SCL, n ? lista : " ninguem");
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
    envio_pronto = xSemaphoreCreateBinary();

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
    io_cfg.trans_queue_depth = 16;  // o quadro inteiro vai em ~11 pedaços
    io_cfg.on_color_trans_done = ao_terminar_envio;
    io_cfg.lcd_cmd_bits = 32;
    io_cfg.lcd_param_bits = 8;
    io_cfg.flags.quad_mode = 1;
    io_cfg.flags.psram_dma_direct = 1;  // o quadro inteiro fica na PSRAM, como na dev240
    ESP_ERROR_CHECK(esp_lcd_new_panel_io_spi((esp_lcd_spi_bus_handle_t)SPI2_HOST, &io_cfg, &io));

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

    gpio_set_level(PINO_LUZ, 1);
    ESP_LOGI(TAG, "Tela SPD2010 %dx%d ligada (QSPI %d MHz)", LARGURA, ALTURA, VELOCIDADE_HZ / 1000000);

    usb_serial_jtag_driver_config_t usb = {};
    usb.rx_buffer_size = 256;
    usb.tx_buffer_size = 256;
    serial_usb = usb_serial_jtag_driver_install(&usb) == ESP_OK;
}

void esperar_envio() {
    if (envio_pendente) {
        xSemaphoreTake(envio_pronto, portMAX_DELAY);
        envio_pendente = false;
    }
}

void enviar_quadro(const uint16_t* pixels) {
    esperar_envio();
    ESP_ERROR_CHECK(esp_lcd_panel_draw_bitmap(painel, 0, 0, LARGURA, ALTURA, pixels));
    xSemaphoreTake(envio_pronto, portMAX_DELAY);
}

void enviar_faixa(int y0, int altura, const uint16_t* pixels) {
    esperar_envio();
    ESP_ERROR_CHECK(esp_lcd_panel_draw_bitmap(painel, 0, y0, LARGURA, y0 + altura, pixels));
    envio_pendente = true;
}

bool botao_boot() { return gpio_get_level(GPIO_NUM_0) == 0; }

bool toque() { return false; }  // parte 2: touch da tela

// Som e movimento: parte 2. Até lá, o microfone devolve silêncio no ritmo certo e o
// alto-falante só espera o tempo do som (as tarefas de áudio continuam rodando igual).
int ler_microfone(int16_t* destino, int n) {
    std::memset(destino, 0, n * sizeof(int16_t));
    vTaskDelay(pdMS_TO_TICKS(n * 1000 / TAXA_MICROFONE));
    return n;
}

void tocar(const int16_t*, int n) { vTaskDelay(pdMS_TO_TICKS(n * 1000 / TAXA_ALTO_FALANTE)); }

void parar_som() {}

bool iniciar_movimento() { return false; }

bool ler_movimento(float*, float*) { return false; }

int ler_serial(char* destino, int max) {
    if (!serial_usb) return 0;
    const int r = usb_serial_jtag_read_bytes(destino, max, 0);
    return r > 0 ? r : 0;
}

}  // namespace placa
