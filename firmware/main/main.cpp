// Astral Boy v2 — Etapa 3: o seu bichinho
// Portão: o bichinho exportado do editor (main/bichinho_teste.h) vivo na tela a 30 quadros por
// segundo: molas, piscar, olhar que passeia, respiração. O comando `pose <nome>` no monitor
// serial troca a pose (`pose` sozinho lista as poses). O botão BOOT passa para a próxima pose.
//
// Cada quadro: o animador anda, monta o rosto numa lista de desenho, e a tela é desenhada em
// faixas de FAIXA linhas na RAM interna. Enquanto uma faixa vai para a tela (DMA), a próxima
// já está sendo desenhada.
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <new>

#include "animador.h"
#include "bichinho_teste.h"
#include "desenho.h"
#include "esp_app_desc.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_random.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "placa.h"
#include "rosto.h"

namespace {

const char* TAG = "astral";
constexpr int FAIXA = 40;                    // linhas por faixa
constexpr int64_t QUADRO_US = 1000000 / 30;  // 30 quadros por segundo

const nebulosa::Bichinho& B = bichinho_teste::BICHINHO;

void listar_poses(const nebulosa::Animador& anim) {
    char linha[256];
    int n = 0;
    for (int i = 0; i < B.n_poses && n < int(sizeof(linha)) - 24; i++)
        n += std::snprintf(linha + n, sizeof(linha) - n, "%s%s", i ? ", " : "", B.poses[i].id);
    ESP_LOGI(TAG, "Poses: %s (agora: %s). Troque com: pose <nome>", linha, B.poses[anim.pose()].id);
}

// Junta o que chega do monitor serial em linhas e executa os comandos.
void ler_comandos(nebulosa::Animador& anim) {
    static char linha[48];
    static int n = 0;
    char buf[32];
    const int r = placa::ler_serial(buf, sizeof(buf));
    for (int i = 0; i < r; i++) {
        const char c = buf[i];
        if (c != '\r' && c != '\n') {
            if (n < int(sizeof(linha)) - 1) linha[n++] = c;
            continue;
        }
        if (n == 0) continue;
        linha[n] = 0;
        n = 0;
        char* cmd = linha;
        while (*cmd == ' ') cmd++;
        if (std::strncmp(cmd, "pose", 4) == 0 && (cmd[4] == 0 || cmd[4] == ' ')) {
            char* nome = cmd + 4;
            while (*nome == ' ') nome++;
            if (*nome == 0) {
                listar_poses(anim);
                continue;
            }
            const int p = anim.achar_pose(nome);
            if (p < 0) {
                ESP_LOGW(TAG, "Nao conheco a pose '%s'", nome);
                listar_poses(anim);
            } else {
                anim.escolher_pose(p);
                ESP_LOGI(TAG, "Pose: %s (%s)", B.poses[p].id, B.poses[p].nome);
            }
        } else {
            ESP_LOGW(TAG, "Comando desconhecido '%s'. Use: pose <nome>", cmd);
        }
    }
}

}  // namespace

extern "C" void app_main(void) {
    ESP_LOGI(TAG, "Astral Boy v2 - versao %s", esp_app_get_description()->version);
    placa::iniciar();

    const int w = placa::largura(), h = placa::altura();
    // Tudo do desenho fica na RAM interna (rápida): a faixa (~77 KB) e as duas faixas que vão
    // para a tela (19 KB cada, com DMA). A cena (lista de desenho do quadro) e o animador também.
    void* memoria = heap_caps_malloc(desenho::Quadro::bytes_necessarios(w, FAIXA), MALLOC_CAP_INTERNAL);
    uint16_t* envio[2];
    for (auto& e : envio)
        e = static_cast<uint16_t*>(
            heap_caps_malloc(w * FAIXA * sizeof(uint16_t), MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL));
    void* cena_mem = heap_caps_malloc(sizeof(nebulosa::Cena), MALLOC_CAP_INTERNAL);
    void* anim_mem = heap_caps_malloc(sizeof(nebulosa::Animador), MALLOC_CAP_INTERNAL);
    if (!memoria || !envio[0] || !envio[1] || !cena_mem || !anim_mem) {
        ESP_LOGE(TAG, "Sem memoria para o desenho");
        return;
    }
    auto* cena = new (cena_mem) nebulosa::Cena();
    const desenho::Cantos cantos(w, h);  // cantos pretos calculados uma vez
    auto* anim = new (anim_mem) nebulosa::Animador(B, esp_random());
    ESP_LOGI(TAG, "Bichinho %s: %d formas, %d poses", B.codigo, B.n_formas, B.n_poses);
    listar_poses(*anim);

    int quadros = 0, faixa_envio = 0;
    int64_t t_animar = 0, t_desenho = 0, t_espera = 0, t_cantos = 0, t_conversao = 0;
    int64_t ultimo = esp_timer_get_time(), ultimo_aviso = ultimo;
    bool avisou_estouro = false;
    bool boot_antes = false;
    int64_t boot_desde = 0;
    while (true) {
        const int64_t t0 = esp_timer_get_time();
        ler_comandos(*anim);
        // botão BOOT: cada apertada (firme por 30 ms) passa para a próxima pose
        const bool boot = placa::botao_boot();
        if (boot && !boot_antes) boot_desde = t0;
        if (boot && boot_desde >= 0 && t0 - boot_desde >= 30000) {
            const int p = (anim->pose() + 1) % B.n_poses;
            anim->escolher_pose(p);
            ESP_LOGI(TAG, "Pose: %s (%s) pelo botao BOOT", B.poses[p].id, B.poses[p].nome);
            boot_desde = -1;  // só uma vez por apertada
        }
        boot_antes = boot;
        anim->passo(float(t0 - ultimo) / 1e6f);
        ultimo = t0;
        anim->montar(*cena);
        if (cena->estourou() && !avisou_estouro) {
            ESP_LOGW(TAG, "A cena estourou (pontos ou formas demais): o rosto pode sair incompleto");
            avisou_estouro = true;
        }
        const desenho::Lista lista = cena->lista();
        const int64_t t1 = esp_timer_get_time();
        int64_t espera = 0;
        for (int y0 = 0; y0 < h; y0 += FAIXA) {
            const int fh = h - y0 < FAIXA ? h - y0 : FAIXA;
            desenho::Quadro q(w, fh, memoria);
            q.definir_escala(w / 412.f);  // o editor desenha num quadrado de 412
            q.definir_faixa(y0, h);
            q.limpar(cena->fundo);
            desenho::desenhar_lista(q, lista);
            const int64_t tc = esp_timer_get_time();
            q.cantos_redondos(cantos);
            const int64_t tv = esp_timer_get_time();
            uint16_t* destino = envio[faixa_envio];
            q.para_rgb565(destino);
            const int64_t te = esp_timer_get_time();
            t_cantos += tv - tc;
            t_conversao += te - tv;
            placa::enviar_faixa(y0, fh, destino);  // espera a faixa anterior terminar
            espera += esp_timer_get_time() - te;
            faixa_envio ^= 1;
        }
        const int64_t t2 = esp_timer_get_time();
        t_animar += t1 - t0;
        t_desenho += t2 - t1 - espera;
        t_espera += espera;
        quadros++;

        if (t2 - ultimo_aviso >= 1000000) {
            ESP_LOGI(TAG,
                     "%d quadros por segundo | por quadro: animar %.1f ms, desenhar %.1f ms (cantos %.1f, conversao %.1f), "
                     "esperar a tela %.1f ms | pose %s",
                     quadros, t_animar / 1000.f / quadros, t_desenho / 1000.f / quadros, t_cantos / 1000.f / quadros,
                     t_conversao / 1000.f / quadros, t_espera / 1000.f / quadros, B.poses[anim->pose()].id);
            quadros = 0;
            t_animar = t_desenho = t_espera = t_cantos = t_conversao = 0;
            ultimo_aviso = t2;
        }
        // 30 quadros por segundo: dorme o que sobrar (e sempre um pouco, para as outras tarefas)
        const int64_t sobra_us = QUADRO_US - (esp_timer_get_time() - t0);
        vTaskDelay(sobra_us >= 2000 ? pdMS_TO_TICKS(sobra_us / 1000) : 1);
    }
}
