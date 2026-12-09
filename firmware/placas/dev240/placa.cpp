// Placa dev240: ESP32-S3 N16R8 na protoboard + tela ST7789 1,54" 240x240 (SPI).
// Pinos da montagem da v1 (config.h de lama-av/astral-boy, 05/11/2026).
#include "placa.h"

#include "driver/gpio.h"
#include "driver/i2s_std.h"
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
// ---- Pinos do som (etapa 5) ----
// Microfone INMP441 (I2S 0, só recebe): WS 11, SCK 10, DIN 12
constexpr gpio_num_t PINO_MIC_WS = GPIO_NUM_11;
constexpr gpio_num_t PINO_MIC_SCK = GPIO_NUM_10;
constexpr gpio_num_t PINO_MIC_DIN = GPIO_NUM_12;
// Amplificador MAX98357A (I2S 1, só envia): DOUT 8, BCLK 17, LRCK 18
constexpr gpio_num_t PINO_AMP_DOUT = GPIO_NUM_8;
constexpr gpio_num_t PINO_AMP_BCLK = GPIO_NUM_17;
constexpr gpio_num_t PINO_AMP_LRCK = GPIO_NUM_18;

// O INMP441 manda 24 bits no alto dos 32. A v1 (XiaoZhi) usava >> 12, mas nesta montagem o
// som saturava (sala quieta ~3000, palma e música batendo no teto de 32767, o que apaga a
// batida). Com >> 14 a sala quieta fica em ~550-1000, a faixa medida na v1 (600-1400), e os
// números dos ouvidos da v1 continuam valendo.
constexpr int DESLOCAMENTO_MIC = 14;

i2s_chan_handle_t microfone = nullptr;
i2s_chan_handle_t alto_falante = nullptr;
bool alto_falante_ligado = false;

void iniciar_som() {
    // Microfone: o INMP441 manda 24 bits dentro de 32, no canal esquerdo (pino L/R no GND),
    // como na v1.
    i2s_chan_config_t mic_cfg = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_MASTER);
    mic_cfg.dma_desc_num = 6;
    mic_cfg.dma_frame_num = 160;  // 10 ms por pedaço, como os ouvidos leem
    ESP_ERROR_CHECK(i2s_new_channel(&mic_cfg, nullptr, &microfone));
    i2s_std_config_t mic = {};
    mic.clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(placa::TAXA_MICROFONE);
    mic.slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_32BIT, I2S_SLOT_MODE_MONO);
    mic.slot_cfg.slot_mask = I2S_STD_SLOT_LEFT;
    mic.gpio_cfg.mclk = I2S_GPIO_UNUSED;
    mic.gpio_cfg.bclk = PINO_MIC_SCK;
    mic.gpio_cfg.ws = PINO_MIC_WS;
    mic.gpio_cfg.dout = I2S_GPIO_UNUSED;
    mic.gpio_cfg.din = PINO_MIC_DIN;
    ESP_ERROR_CHECK(i2s_channel_init_std_mode(microfone, &mic));
    ESP_ERROR_CHECK(i2s_channel_enable(microfone));

    // Alto-falante: 16 bits, o mesmo som nos dois canais. Fica desligado até ter som; com o
    // canal desligado os pinos continuam presos (não ficam soltos captando ruído).
    i2s_chan_config_t amp_cfg = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_1, I2S_ROLE_MASTER);
    amp_cfg.dma_desc_num = 6;
    amp_cfg.dma_frame_num = 240;
    amp_cfg.auto_clear = true;
    ESP_ERROR_CHECK(i2s_new_channel(&amp_cfg, &alto_falante, nullptr));
    i2s_std_config_t amp = {};
    amp.clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(placa::TAXA_ALTO_FALANTE);
    amp.slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_MONO);
    amp.slot_cfg.slot_mask = I2S_STD_SLOT_BOTH;
    amp.gpio_cfg.mclk = I2S_GPIO_UNUSED;
    amp.gpio_cfg.bclk = PINO_AMP_BCLK;
    amp.gpio_cfg.ws = PINO_AMP_LRCK;
    amp.gpio_cfg.dout = PINO_AMP_DOUT;
    amp.gpio_cfg.din = I2S_GPIO_UNUSED;
    ESP_ERROR_CHECK(i2s_channel_init_std_mode(alto_falante, &amp));
    ESP_LOGI(TAG, "Som ligado: microfone %d Hz, alto-falante %d Hz", placa::TAXA_MICROFONE,
             placa::TAXA_ALTO_FALANTE);
}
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

    // Microfone e alto-falante. Os pinos do amplificador nunca ficam soltos (soltos, ele
    // capta o ruído dos fios da tela e chia).
    iniciar_som();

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

int ler_microfone(int16_t* destino, int n) {
    static int32_t bruto[256];
    int feitas = 0;
    while (feitas < n) {
        const int pedir = n - feitas < 256 ? n - feitas : 256;
        size_t lidos = 0;
        if (i2s_channel_read(microfone, bruto, pedir * sizeof(int32_t), &lidos, portMAX_DELAY) != ESP_OK) break;
        const int k = int(lidos / sizeof(int32_t));
        for (int i = 0; i < k; i++) {  // 32 bits >> DESLOCAMENTO_MIC, limitado a 16 bits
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
        // fila cheia de zeros antes de ligar, para começar sem estalo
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
