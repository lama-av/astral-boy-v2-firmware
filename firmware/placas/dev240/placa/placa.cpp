// Placa dev240: ESP32-S3 N16R8 na protoboard + tela ST7789 1,54" 240x240 (SPI).
// Pinos da montagem da v1 (config.h de lama-av/astral-boy, 05/11/2026).
#include "placa.h"

#include <cstring>
#include <cmath>

#include "driver/gpio.h"
#include "driver/i2c_master.h"
#include "driver/i2s_std.h"
#include "driver/spi_master.h"
#include "driver/uart.h"
#include "driver/usb_serial_jtag.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_panel_st7789.h"
#include <cstdio>

#include "esp_log.h"
#include "esp_sleep.h"
#include "esp_timer.h"
#include "esp_rom_sys.h"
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
// Toque TTP223: 13 (saiu do projeto na Bíblia de 09/12/2026; continua lido enquanto estiver na
// protoboard, e sem ele o pino fica em 0) | Botão BOOT: 0 (em uso desde a etapa 4) | Bateria: 9

// MPU6050 (I2C): SDA 14, SCL 21, endereço 0x68 (ou 0x69 se o AD0 estiver ligado no 3,3 V)
constexpr gpio_num_t PINO_SDA = GPIO_NUM_14;
constexpr gpio_num_t PINO_SCL = GPIO_NUM_21;
constexpr float ACEL_POR_G = 4096.f;    // escala de ±8 g (sacudir passa de 2 g fácil)
constexpr float GIRO_POR_GRAU = 65.5f;  // escala de ±500 graus por segundo
i2c_master_dev_handle_t mpu = nullptr;
i2c_master_bus_handle_t barramento_mpu = nullptr;
int falhas_mpu = 0;
int64_t ultimo_religar_us = 0;

bool escrever_mpu(uint8_t reg, uint8_t valor) {
    const uint8_t b[2] = {reg, valor};
    return i2c_master_transmit(mpu, b, 2, 20) == ESP_OK;
}

constexpr int LARGURA = 240;
constexpr int ALTURA = 240;

// Ajustes que mudam de lote para lote da tela de 1,54".
constexpr bool INVERTER_CORES = true;  // a v1 usava true
constexpr int DESLOCAMENTO_X = 0;
constexpr int DESLOCAMENTO_Y = 0;      // se a imagem aparecer cortada, teste 80
constexpr int VELOCIDADE_SPI_HZ = 80 * 1000 * 1000;  // 80 MHz: o quadro inteiro vai em ~12 ms (40 MHz: ~23 ms)

esp_lcd_panel_handle_t painel = nullptr;
esp_lcd_panel_io_handle_t io_tela = nullptr;
SemaphoreHandle_t envio_pronto = nullptr, comecar_envio = nullptr, pedaco_livre = nullptr;
constexpr int LINHAS_POR_ENVIO = 20;
uint16_t* pedacos[2] = {nullptr, nullptr};
const uint16_t* quadro_a_enviar = nullptr;
int envio_y0 = 0, envio_altura = 0;
bool envio_pendente = false;
bool serial_uart = false, serial_usb = false;

bool ao_terminar_envio(esp_lcd_panel_io_handle_t, esp_lcd_panel_io_event_data_t*, void*) {
    BaseType_t acordar = pdFALSE;
    xSemaphoreGiveFromISR(pedaco_livre, &acordar);
    return acordar == pdTRUE;
}

// Copia o quadro da PSRAM aos pedaços para a RAM interna, e a tela lê de lá. Lendo direto da PSRAM, o
// envio ficava sem dados quando os dois núcleos desenhavam muito ("DMA TX underflow") e o toy reiniciava.
void tarefa_tela(void*) {
    while (true) {
        xSemaphoreTake(comecar_envio, portMAX_DELAY);
        const int x0 = DESLOCAMENTO_X, x1 = x0 + LARGURA - 1;
        const int y0 = envio_y0 + DESLOCAMENTO_Y, y1 = y0 + envio_altura - 1;
        const uint8_t col[4] = {uint8_t(x0 >> 8), uint8_t(x0), uint8_t(x1 >> 8), uint8_t(x1)};
        const uint8_t lin[4] = {uint8_t(y0 >> 8), uint8_t(y0), uint8_t(y1 >> 8), uint8_t(y1)};
        esp_lcd_panel_io_tx_param(io_tela, 0x2A, col, 4);
        esp_lcd_panel_io_tx_param(io_tela, 0x2B, lin, 4);
        for (int y = 0, qual = 0; y < envio_altura; y += LINHAS_POR_ENVIO, qual ^= 1) {
            const int n = envio_altura - y < LINHAS_POR_ENVIO ? envio_altura - y : LINHAS_POR_ENVIO;
            const size_t bytes = size_t(LARGURA) * n * sizeof(uint16_t);
            if (xSemaphoreTake(pedaco_livre, pdMS_TO_TICKS(200)) != pdTRUE) {
                ESP_LOGW(TAG, "A tela parou de receber");
                break;
            }
            std::memcpy(pedacos[qual], quadro_a_enviar + size_t(y) * LARGURA, bytes);
            // 0x2C começa a escrever na janela; 0x3C continua de onde parou
            if (esp_lcd_panel_io_tx_color(io_tela, y ? 0x3C : 0x2C, pedacos[qual], bytes) != ESP_OK) {
                ESP_LOGW(TAG, "Pedaco perdido no envio para a tela");
                xSemaphoreGive(pedaco_livre);
            }
        }
        for (int i = 0; i < 2; i++) xSemaphoreTake(pedaco_livre, pdMS_TO_TICKS(200));  // o último terminou
        xSemaphoreGive(pedaco_livre);
        xSemaphoreGive(pedaco_livre);
        xSemaphoreGive(envio_pronto);
    }
}

}  // namespace

namespace placa {

int largura() { return LARGURA; }
int altura() { return ALTURA; }

void iniciar() {
    envio_pronto = xSemaphoreCreateBinary();
    comecar_envio = xSemaphoreCreateBinary();
    pedaco_livre = xSemaphoreCreateCounting(2, 2);
    for (auto& p : pedacos)
        p = static_cast<uint16_t*>(heap_caps_malloc(size_t(LARGURA) * LINHAS_POR_ENVIO * 2, MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL));
    ESP_ERROR_CHECK(pedacos[0] && pedacos[1] ? ESP_OK : ESP_ERR_NO_MEM);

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
    barramento.max_transfer_sz = LARGURA * LINHAS_POR_ENVIO * sizeof(uint16_t);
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
    io_tela = io;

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

    xTaskCreatePinnedToCore(tarefa_tela, "tela", 4096, nullptr, 10, nullptr, 1);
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
    enviar_faixa(0, ALTURA, pixels);
    esperar_envio();
}

void esperar_envio() {
    if (envio_pendente) {
        xSemaphoreTake(envio_pronto, portMAX_DELAY);
        envio_pendente = false;
    }
}

void enviar_faixa(int y0, int altura, const uint16_t* pixels) {
    esperar_envio();
    quadro_a_enviar = pixels;
    envio_y0 = y0;
    envio_altura = altura;
    envio_pendente = true;
    xSemaphoreGive(comecar_envio);
}

void deslocar(int, int) {}  // só a tela da ws146c marca
float bateria_volts() { return 0; }
bool no_computador() { return true; }  // nunca dorme sozinha: não teria o que a acordasse
bool acordou_do_sono() { return false; }
const Shield& shield() {
    static const Shield nenhum;  // na dev240 as peças do shield nunca foram ligadas
    return nenhum;
}
void listar_i2c(char* texto, int max) { std::snprintf(texto, max, " (nao se aplica)"); }
void ao_desligar(void (*)()) {}  // sem botão PWR
bool so_conferindo() { return false; }
bool cochilar(int, bool) {  // ligada por cabo: não economiza, só espera
    vTaskDelay(pdMS_TO_TICKS(50));
    return false;
}
const char* ultimo_cochilo() { return "Sono leve: esta placa nao tem"; }
void dormir(int segundos) {
    gpio_set_level(PINO_LUZ, 0);
    esp_sleep_enable_timer_wakeup(uint64_t(segundos > 0 ? segundos : 60) * 1000000);
    esp_deep_sleep_start();
}
void luz(bool acesa) { gpio_set_level(PINO_LUZ, acesa ? 1 : 0); }

bool botao_boot() { return gpio_get_level(GPIO_NUM_0) == 0; }

bool toque(int& x, int& y) {
    x = largura() / 2, y = altura() / 2;
    return gpio_get_level(GPIO_NUM_13) == 1;
}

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

// Tenta achar o MPU6050 com estes pinos. Devolve o endereço (0 se não respondeu).
// Acorda e configura o sensor (também usado para religar depois de um mau contato).
static bool configurar_mpu() {
    bool ok = escrever_mpu(0x6B, 0x01);  // acorda, relógio do giroscópio
    vTaskDelay(pdMS_TO_TICKS(10));
    ok &= escrever_mpu(0x1A, 0x03);  // filtro de 44 Hz (tira o tremido sem atrasar o gesto)
    ok &= escrever_mpu(0x19, 0x09);  // 100 leituras por segundo
    ok &= escrever_mpu(0x1B, 0x08);  // giro ±500 graus/s
    ok &= escrever_mpu(0x1C, 0x10);  // aceleração ±8 g
    return ok;
}

static uint16_t procurar_mpu(gpio_num_t sda, gpio_num_t scl, i2c_master_bus_handle_t& barramento) {
    i2c_master_bus_config_t bus = {};
    bus.i2c_port = -1;
    bus.sda_io_num = sda;
    bus.scl_io_num = scl;
    bus.clk_source = I2C_CLK_SRC_DEFAULT;
    bus.glitch_ignore_cnt = 7;
    bus.flags.enable_internal_pullup = 1;  // os módulos GY-521 já têm resistores; não atrapalha
    if (i2c_new_master_bus(&bus, &barramento) != ESP_OK) return 0;
    const uint16_t enderecos[2] = {0x68, 0x69};
    for (uint16_t e : enderecos)
        if (i2c_master_probe(barramento, e, 50) == ESP_OK) return e;
    i2c_del_master_bus(barramento);
    return 0;
}

bool ler_passos(uint32_t&) { return false; }  // o MPU6050 só conta com um programa dentro dele

bool iniciar_movimento() {
    // Diagnóstico: parado, com resistor puxando para cima, as duas linhas têm que ler 1.
    // 0 = fio encostando no GND, sensor sem energia puxando para baixo, ou pino errado.
    const gpio_num_t pinos[2] = {PINO_SDA, PINO_SCL};
    int nivel[2];
    for (int i = 0; i < 2; i++) {
        gpio_reset_pin(pinos[i]);
        gpio_set_direction(pinos[i], GPIO_MODE_INPUT);
        gpio_set_pull_mode(pinos[i], GPIO_PULLUP_ONLY);
    }
    vTaskDelay(pdMS_TO_TICKS(2));
    for (int i = 0; i < 2; i++) nivel[i] = gpio_get_level(pinos[i]);
    if (nivel[0] == 0 && nivel[1] == 1) {
        // SDA presa: o sensor pode ter travado no meio de uma leitura (a placa reiniciou na hora).
        // 9 pulsos no SCL deixam ele terminar e soltar a linha; depois um "fim" (STOP).
        gpio_set_direction(PINO_SCL, GPIO_MODE_INPUT_OUTPUT_OD);
        for (int k = 0; k < 9 && gpio_get_level(PINO_SDA) == 0; k++) {
            gpio_set_level(PINO_SCL, 0);
            esp_rom_delay_us(10);
            gpio_set_level(PINO_SCL, 1);
            esp_rom_delay_us(10);
        }
        gpio_set_direction(PINO_SDA, GPIO_MODE_INPUT_OUTPUT_OD);
        gpio_set_level(PINO_SDA, 0);
        esp_rom_delay_us(10);
        gpio_set_level(PINO_SDA, 1);
        esp_rom_delay_us(10);
        gpio_set_direction(PINO_SDA, GPIO_MODE_INPUT);
        gpio_set_direction(PINO_SCL, GPIO_MODE_INPUT);
        const int agora = gpio_get_level(PINO_SDA);
        ESP_LOGW(TAG, "Movimento: SDA estava presa em 0; dei 9 pulsos no SCL: agora SDA = %d%s", agora,
                 agora ? " (destravou!)" : " (continua presa: deve ser fio)");
        nivel[0] = agora;
    }
    i2c_master_bus_handle_t barramento;
    uint16_t endereco = procurar_mpu(PINO_SDA, PINO_SCL, barramento);
    if (!endereco) {
        endereco = procurar_mpu(PINO_SCL, PINO_SDA, barramento);  // fios trocados?
        if (endereco)
            ESP_LOGW(TAG, "Movimento: achei o sensor com SDA e SCL TROCADOS (SDA no %d, SCL no %d). Funciona assim, "
                          "mas o certo e trocar os fios.", PINO_SCL, PINO_SDA);
    }
    if (!endereco) {
        ESP_LOGW(TAG, "Movimento: o MPU6050 nao respondeu (nem com SDA/SCL trocados). Linhas paradas: GPIO %d = %d, "
                      "GPIO %d = %d (as duas deviam ser 1). Confira VCC no 3V3, GND no GND, SDA no %d e SCL no %d.",
                 PINO_SDA, nivel[0], PINO_SCL, nivel[1], PINO_SDA, PINO_SCL);
        return false;
    }
    i2c_device_config_t dev = {};
    dev.dev_addr_length = I2C_ADDR_BIT_LEN_7;
    dev.device_address = endereco;
    dev.scl_speed_hz = 100000;  // devagar: fios de protoboard e resistores fracos aguentam melhor
    if (i2c_master_bus_add_device(barramento, &dev, &mpu) != ESP_OK) return false;
    barramento_mpu = barramento;
    uint8_t reg = 0x75, quem = 0;  // WHO_AM_I: 0x68 no original; cópias dão 0x70, 0x72, 0x98...
    i2c_master_transmit_receive(mpu, &reg, 1, &quem, 1, 20);
    const bool ok = escrever_mpu(0x6B, 0x80);  // reinicia
    vTaskDelay(pdMS_TO_TICKS(100));
    configurar_mpu();
    ESP_LOGI(TAG, "Movimento: MPU6050 no endereco 0x%02X (quem sou eu = 0x%02X)%s", endereco, quem,
             ok ? "" : " - mas nao aceitou o comando");
    return ok;
}

// Uma leitura crua (14 bytes a partir de 0x3B). Devolve o erro do I2C, ou ESP_ERR_INVALID_RESPONSE
// se os bytes não fazem sentido.
static esp_err_t ler_bloco(uint8_t b[14]) {
    uint8_t reg = 0x3B;
    const esp_err_t e = i2c_master_transmit_receive(mpu, &reg, 1, b, 14, 20);
    if (e != ESP_OK) return e;
    // Tudo 0 ou tudo 0xFF = ninguém respondeu de verdade. Terminando em FF FF FF FF = o sensor
    // soltou a linha no meio da leitura (piscou a alimentação ou o contato). Giro todo exatamente
    // 0 = o sensor acabou de religar e ainda não mediu (o giro de verdade sempre tem um tremidinho).
    int ff_no_fim = 0;
    while (ff_no_fim < 14 && b[13 - ff_no_fim] == 0xFF) ff_no_fim++;
    if (ff_no_fim >= 4) return ESP_ERR_INVALID_RESPONSE;
    bool zero = true, cheio = true, giro_zero = true;
    for (int i = 0; i < 14; i++) {
        if (i == 6 || i == 7) continue;  // temperatura
        zero &= b[i] == 0;
        cheio &= b[i] == 0xFF;
        if (i >= 8) giro_zero &= b[i] == 0;
    }
    return zero || cheio || giro_zero ? ESP_ERR_INVALID_RESPONSE : ESP_OK;
}

bool ler_movimento(float acel[3], float giro[3]) {
    if (!mpu) return false;
    static int seguidas = 0;
    static esp_err_t ultimo_erro = ESP_OK;
    // Lê duas vezes e só aceita se as duas concordam: com fio ruim, um bit trocado no caminho
    // vira um tranco que não existiu. (O sensor mede 100 vezes por segundo; duas leituras
    // seguidas quase sempre pegam a mesma medida, ou duas muito parecidas.)
    uint8_t b[14], c[14];
    esp_err_t e = ler_bloco(b);
    if (e == ESP_OK) e = ler_bloco(c);
    float a1[3], g1[3];
    auto palavra = [](const uint8_t* x, int i) { return int16_t((x[i] << 8) | x[i + 1]); };
    if (e == ESP_OK) {
        for (int k = 0; k < 3; k++) {
            a1[k] = palavra(b, 2 * k) / ACEL_POR_G;
            g1[k] = palavra(b, 8 + 2 * k) / GIRO_POR_GRAU;  // 6 e 7 são a temperatura
            acel[k] = palavra(c, 2 * k) / ACEL_POR_G;
            giro[k] = palavra(c, 8 + 2 * k) / GIRO_POR_GRAU;
            if (std::fabs(acel[k] - a1[k]) > .25f || std::fabs(giro[k] - g1[k]) > 40) e = ESP_ERR_INVALID_CRC;
        }
    }
    // Logo depois de religar, as leituras também não valem.
    if (e == ESP_OK && esp_timer_get_time() - ultimo_religar_us < 60000) return false;
    if (e == ESP_OK) {
        seguidas = 0;
        return true;
    }
    falhas_mpu++;
    ultimo_erro = e;
    // Falha solta: só pula. Muitas seguidas: religa (no máximo duas vezes por segundo).
    const int64_t agora = esp_timer_get_time();
    if (++seguidas >= 10 && agora - ultimo_religar_us > 500000) {
        seguidas = 0;
        ultimo_religar_us = agora;
        i2c_master_bus_reset(barramento_mpu);
        configurar_mpu();
        ESP_LOGW(TAG, "Movimento: o sensor parou de responder; religuei (falhas ate agora: %d, ultimo erro: %s)",
                 falhas_mpu, esp_err_to_name(ultimo_erro));
    }
    // A cada 200 falhas, um resumo (para saber se o fio está ruim).
    if (falhas_mpu % 200 == 0)
        ESP_LOGW(TAG, "Movimento: %d leituras ruins ate agora (ultima: %s) - fio do sensor com mau contato?",
                 falhas_mpu, esp_err_to_name(ultimo_erro));
    return false;
}

// A dev240 não tem relógio: a hora vale só enquanto estiver ligada.
bool ler_hora(uint32_t&) { return false; }
bool acertar_hora(uint32_t) { return false; }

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
