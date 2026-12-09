// Placa dev240: ESP32-S3 N16R8 na protoboard + tela ST7789 1,54" 240x240 (SPI).
// Pinos da montagem da v1 (config.h de lama-av/astral-boy, 05/11/2026).
#include "placa.h"

#include "driver/gpio.h"
#include "driver/spi_master.h"
#include "driver/uart.h"
#include "driver/usb_serial_jtag.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_panel_st7789.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"

namespace {

const char* TAG = "placa";

// ---- Pinos da tela ----
constexpr gpio_num_t PINO_CLK = GPIO_NUM_4;
constexpr gpio_num_t PINO_MOSI = GPIO_NUM_5;
constexpr gpio_num_t PINO_CS = GPIO_NUM_6;
constexpr gpio_num_t PINO_DC = GPIO_NUM_7;
constexpr gpio_num_t PINO_RST = GPIO_NUM_15;
constexpr gpio_num_t PINO_LUZ = GPIO_NUM_16;

// ---- Pinos que entram nas próximas etapas (anotados aqui para não esquecer) ----
// Microfone INMP441: WS 11, SCK 10, DIN 12
// Amplificador MAX98357A: DOUT 8, BCLK 17, LRCK 18 (por enquanto presos em 0: ver iniciar())
// Toque TTP223: 13 e Botão BOOT: 0 (em uso desde a etapa 4) | Divisor da bateria: 9
// MPU6050 (I2C): SDA 14, SCL 21

constexpr int LARGURA = 240;
constexpr int ALTURA = 240;

// Ajustes que mudam de lote para lote da tela de 1,54".
constexpr bool INVERTER_CORES = true;  // a v1 usava true
constexpr int DESLOCAMENTO_X = 0;
constexpr int DESLOCAMENTO_Y = 0;      // se a imagem aparecer cortada, teste 80
constexpr int VELOCIDADE_SPI_HZ = 40 * 1000 * 1000;  // 40 MHz; depois testar 80 MHz

esp_lcd_panel_handle_t painel = nullptr;
SemaphoreHandle_t envio_pronto = nullptr;
bool envio_pendente = false;
bool serial_uart = false, serial_usb = false;

bool ao_terminar_envio(esp_lcd_panel_io_handle_t, esp_lcd_panel_io_event_data_t*, void*) {
    BaseType_t acordar = pdFALSE;
    xSemaphoreGiveFromISR(envio_pronto, &acordar);
    return acordar == pdTRUE;
}

}  // namespace

namespace placa {

int largura() { return LARGURA; }
int altura() { return ALTURA; }

void iniciar() {
    envio_pronto = xSemaphoreCreateBinary();

    // Luz de fundo começa apagada, para não mostrar lixo da memória da tela.
    gpio_config_t luz = {};
    luz.pin_bit_mask = 1ULL << PINO_LUZ;
    luz.mode = GPIO_MODE_OUTPUT;
    ESP_ERROR_CHECK(gpio_config(&luz));
    gpio_set_level(PINO_LUZ, 0);

    // Botão BOOT (pino 0): solto = 1, apertado = 0
    gpio_config_t boot = {};
    boot.pin_bit_mask = 1ULL << GPIO_NUM_0;
    boot.mode = GPIO_MODE_INPUT;
    boot.pull_up_en = GPIO_PULLUP_ENABLE;
    ESP_ERROR_CHECK(gpio_config(&boot));

    // Sensor de toque TTP223 (pino 13): 1 = encostando (modo padrão do módulo). O pull-down
    // segura o 0 se o módulo estiver desligado.
    gpio_config_t tq = {};
    tq.pin_bit_mask = 1ULL << GPIO_NUM_13;
    tq.mode = GPIO_MODE_INPUT;
    tq.pull_down_en = GPIO_PULLDOWN_ENABLE;
    ESP_ERROR_CHECK(gpio_config(&tq));

    // Amplificador mudo até a etapa do som: com os pinos soltos, ele capta o ruído dos fios
    // da tela e chia no alto-falante. Presos em 0, ele fica sem relógio e se cala.
    gpio_config_t amp = {};
    amp.pin_bit_mask = (1ULL << GPIO_NUM_8) | (1ULL << GPIO_NUM_17) | (1ULL << GPIO_NUM_18);
    amp.mode = GPIO_MODE_OUTPUT;
    ESP_ERROR_CHECK(gpio_config(&amp));
    gpio_set_level(GPIO_NUM_8, 0);
    gpio_set_level(GPIO_NUM_17, 0);
    gpio_set_level(GPIO_NUM_18, 0);

    spi_bus_config_t barramento = {};
    barramento.sclk_io_num = PINO_CLK;
    barramento.mosi_io_num = PINO_MOSI;
    barramento.miso_io_num = -1;
    barramento.quadwp_io_num = -1;
    barramento.quadhd_io_num = -1;
    barramento.max_transfer_sz = LARGURA * ALTURA * sizeof(uint16_t);
    ESP_ERROR_CHECK(spi_bus_initialize(SPI2_HOST, &barramento, SPI_DMA_CH_AUTO));

    esp_lcd_panel_io_handle_t io = nullptr;
    esp_lcd_panel_io_spi_config_t io_cfg = {};
    io_cfg.dc_gpio_num = PINO_DC;
    io_cfg.cs_gpio_num = PINO_CS;
    io_cfg.pclk_hz = VELOCIDADE_SPI_HZ;
    io_cfg.lcd_cmd_bits = 8;
    io_cfg.lcd_param_bits = 8;
    io_cfg.spi_mode = 0;
    io_cfg.trans_queue_depth = 4;
    io_cfg.on_color_trans_done = ao_terminar_envio;
    ESP_ERROR_CHECK(esp_lcd_new_panel_io_spi((esp_lcd_spi_bus_handle_t)SPI2_HOST, &io_cfg, &io));

    esp_lcd_panel_dev_config_t painel_cfg = {};
    painel_cfg.reset_gpio_num = PINO_RST;
    painel_cfg.rgb_ele_order = LCD_RGB_ELEMENT_ORDER_RGB;
    painel_cfg.bits_per_pixel = 16;
    ESP_ERROR_CHECK(esp_lcd_new_panel_st7789(io, &painel_cfg, &painel));

    ESP_ERROR_CHECK(esp_lcd_panel_reset(painel));
    ESP_ERROR_CHECK(esp_lcd_panel_init(painel));
    ESP_ERROR_CHECK(esp_lcd_panel_invert_color(painel, INVERTER_CORES));
    ESP_ERROR_CHECK(esp_lcd_panel_set_gap(painel, DESLOCAMENTO_X, DESLOCAMENTO_Y));
    ESP_ERROR_CHECK(esp_lcd_panel_disp_on_off(painel, true));

    gpio_set_level(PINO_LUZ, 1);
    ESP_LOGI(TAG, "Tela ST7789 %dx%d ligada (SPI %d MHz)", LARGURA, ALTURA, VELOCIDADE_SPI_HZ / 1000000);

    // Leitura do monitor serial: entrada COM (UART0) e USB nativa. As mensagens continuam
    // saindo pelas duas, como antes.
    serial_uart = uart_driver_install(UART_NUM_0, 256, 0, 0, nullptr, 0) == ESP_OK;
    usb_serial_jtag_driver_config_t usb = {};
    usb.rx_buffer_size = 256;
    usb.tx_buffer_size = 256;
    serial_usb = usb_serial_jtag_driver_install(&usb) == ESP_OK;
    if (!serial_uart || !serial_usb)
        ESP_LOGW(TAG, "Leitura do monitor serial: COM %s, USB %s", serial_uart ? "ok" : "falhou",
                 serial_usb ? "ok" : "falhou");
}

void enviar_quadro(const uint16_t* pixels) {
    esperar_envio();
    ESP_ERROR_CHECK(esp_lcd_panel_draw_bitmap(painel, 0, 0, LARGURA, ALTURA, pixels));
    xSemaphoreTake(envio_pronto, portMAX_DELAY);
}

void esperar_envio() {
    if (envio_pendente) {
        xSemaphoreTake(envio_pronto, portMAX_DELAY);
        envio_pendente = false;
    }
}

void enviar_faixa(int y0, int altura, const uint16_t* pixels) {
    esperar_envio();
    ESP_ERROR_CHECK(esp_lcd_panel_draw_bitmap(painel, 0, y0, LARGURA, y0 + altura, pixels));
    envio_pendente = true;
}

bool botao_boot() { return gpio_get_level(GPIO_NUM_0) == 0; }

bool toque() { return gpio_get_level(GPIO_NUM_13) == 1; }

int ler_serial(char* destino, int max) {
    int n = 0;
    if (serial_uart && n < max) {
        int r = uart_read_bytes(UART_NUM_0, destino + n, max - n, 0);
        if (r > 0) n += r;
    }
    if (serial_usb && n < max) {
        int r = usb_serial_jtag_read_bytes(destino + n, max - n, 0);
        if (r > 0) n += r;
    }
    return n;
}

}  // namespace placa
