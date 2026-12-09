// Astral Boy v2 — Etapa 7: movimento
// O acelerômetro (MPU6050) dá vida ao corpo do bichinho:
//   inclinar ou dar um tranco = os olhos escorregam para o lado de baixo e voltam ao meio;
//   sacudir demais = tonto; cair = susto; de cabeça para baixo por 2 s = emburra e liga/desliga o
//   som (silencioso rápido); batidinha no aparelho = cutucada. Caminhar com ele não conta.
//   Física do editor: olhos, boca, pupilas e bochechas soltos, presos pela moldura. Sacudir solta
//   tudo (com gravidade) e eles quicam na borda; parado, voltam ao lugar.
//   Comandos: movimento (números do sensor), calibrar (acha como o sensor está montado),
//             cair, virar, sacudir (fingem o gesto), chacoalhar (sacode de mentira, como o botão
//             do editor), gravidade (soltos o tempo todo, caindo para o lado de baixo).
// Da etapa 6:
// O bichinho nasce do código (AB-XXXX-XXXX-C) pelo sorteio G1 e pelo pacote da espécie, igual ao
// editor Nebulosa (teste dourado no PC: 1.000 DNAs iguais). Comando `nascer` troca de bichinho.
// Da etapa 5 (ouvidos e sons):
//   Microfone: barulho alto de repente = susto; música com batida = dança no ritmo.
//              Só mede volume e batida, na hora; nada é gravado nem enviado.
//   Alto-falante: musiquinha ao ligar, "Iiih!" no susto, "uuuh~" no carinho, música da dança.
// Da etapa 4:
//   Sensor de toque: toque rápido = cutucada (surpresa, depois fecha o olho, depois bravo);
//                    segurar = carinho (e ronrona se continuar segurando).
//   Botão BOOT: apertar = chamado (olha para você); 7 apertos em 3 s = tonto; segurar = carinho.
//   Monitor serial: `ajuda` lista os comandos (cutucar, carinho, chamar, tonto, barulho,
//                   sozinho, estado, pose <nome>, pose auto; e da etapa 5: dancar,
//                   som <nome>, ouvidos, testar ouvidos; e da etapa 6: nascer).
// O rosto, o animador e o desenho em faixas são os da etapa 3.
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <new>

#include "animador.h"
#include "audio.h"
#include "comportamento.h"
#include "desenho.h"
#include "esp_app_desc.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_random.h"
#include "fisica.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "pacote_teste.h"
#include "placa.h"
#include "rosto.h"
#include "sensores.h"
#include "sorteio.h"

namespace {

const char* TAG = "astral";
constexpr int FAIXA = 40;                    // linhas por faixa
constexpr int64_t QUADRO_US = 1000000 / 30;  // 30 quadros por segundo

using comportamento::Comportamento;
using comportamento::Evento;

// Bichinho de partida (docs/DECISOES.md): o padrão do editor.
constexpr const char* CODIGO_PADRAO = "AB-3F9C-21E7-P";
constexpr const char* ARQUETIPO_PADRAO = "equilibrado";
constexpr int EDICAO_PADRAO = nebulosa::PETG;

const nebulosa::Pacote& PACOTE = pacote_teste::PACOTE;
// Dois lugares para o bichinho: o novo nasce no outro e só então entra (se o código for
// inválido, o atual continua).
nebulosa::Nascido* nascidos[2] = {nullptr, nullptr};
int atual = 0;
const nebulosa::Bichinho* B = nullptr;
nebulosa::Animador* anim = nullptr;
Comportamento* comp = nullptr;
void* anim_mem = nullptr;
void* comp_mem = nullptr;

void avisar(const char* texto) { ESP_LOGI("bicho", "%s", texto); }

void contar_bichinho() {
    const nebulosa::Nascido& n = *nascidos[atual];
    ESP_LOGI(TAG, "Bichinho %s | %s | %s | nivel %s | %d formas, %d poses", n.codigo, PACOTE.arquetipos[n.arquetipo].id,
             nebulosa::nome_edicao(n.edicao), nebulosa::nome_nivel(n.nivel), B->n_formas, B->n_poses);
}

// Faz o bichinho do código e troca o animador e o comportamento por novos.
bool nascer(const char* codigo, int arquetipo, int edicao) {
    nebulosa::Nascido& n = *nascidos[atual ^ 1];
    if (const char* erro = nebulosa::nascer(PACOTE, codigo, arquetipo, edicao, n)) {
        ESP_LOGW(TAG, "Nao deu para nascer '%s': %s", codigo, erro);
        return false;
    }
    atual ^= 1;
    B = &n.b;
    if (comp) comp->~Comportamento();
    if (anim) anim->~Animador();
    anim = new (anim_mem) nebulosa::Animador(*B, esp_random());
    comp = new (comp_mem) Comportamento(*anim, *B, avisar, esp_random());
    comp->ao_tocar(audio::tocar);
    contar_bichinho();
    return true;
}

void listar_arquetipos() {
    char linha[160];
    int k = 0;
    for (int i = 0; i < PACOTE.n_arquetipos && k < int(sizeof(linha)) - 24; i++)
        k += std::snprintf(linha + k, sizeof(linha) - k, "%s%s", i ? ", " : "", PACOTE.arquetipos[i].id);
    ESP_LOGI(TAG, "Arquetipos: %s | edicoes: petg, resina", linha);
}

// nascer | nascer novo | nascer <codigo> [arquetipo] [edicao]
void comando_nascer(char* args) {
    const nebulosa::Nascido& n = *nascidos[atual];
    char* tok[3] = {nullptr, nullptr, nullptr};
    int k = 0;
    for (char* t = std::strtok(args, " "); t && k < 3; t = std::strtok(nullptr, " ")) tok[k++] = t;
    if (k == 0) {
        contar_bichinho();
        ESP_LOGI(TAG, "Para trocar: nascer <codigo> [arquetipo] [edicao] | nascer novo (DNA sorteado)");
        listar_arquetipos();
        return;
    }
    int arq = n.arquetipo, ed = n.edicao;
    for (int i = 1; i < k; i++) {
        if (int a = nebulosa::achar_arquetipo(PACOTE, tok[i]); a >= 0)
            arq = a;
        else if (int e = nebulosa::achar_edicao(tok[i]); e >= 0)
            ed = e;
        else {
            ESP_LOGW(TAG, "Nao conheco '%s'", tok[i]);
            listar_arquetipos();
            return;
        }
    }
    char codigo[16];
    if (std::strcmp(tok[0], "novo") == 0)
        std::snprintf(codigo, sizeof(codigo), "%08lX", (unsigned long)esp_random());
    else
        std::snprintf(codigo, sizeof(codigo), "%s", tok[0]);
    nascer(codigo, arq, ed);
}

void listar_poses() {
    char linha[256];
    int n = 0;
    for (int i = 0; i < B->n_poses && n < int(sizeof(linha)) - 24; i++)
        n += std::snprintf(linha + n, sizeof(linha) - n, "%s%s", i ? ", " : "", B->poses[i].id);
    ESP_LOGI(TAG, "Poses: %s", linha);
}

void ajuda() {
    ESP_LOGI(TAG, "Comandos: cutucar | carinho | chamar | tonto | barulho | sozinho | estado | "
                  "pose <nome> (fixa) | pose auto | ajuda");
    ESP_LOGI(TAG, "Som: dancar | som jingle|susto|carinho|danca | ouvidos (numeros a cada 10 s) | "
                  "testar ouvidos (ele escuta a propria musica)");
    ESP_LOGI(TAG, "Bichinho: nascer (mostra) | nascer <codigo> [arquetipo] [edicao] | nascer novo");
    ESP_LOGI(TAG, "Movimento: movimento (numeros do sensor) | calibrar | cair | virar | sacudir | chacoalhar | "
                  "gravidade");
    listar_poses();
}

// ---- Física do rosto ----
// O tranco de verdade (em g) vezes este ganho vira força no rosto. 1 seria a mesma escala da
// gravidade do editor (1 g = 1800); o "Chacoalhar" do editor é bem mais forte que uma mão.
constexpr float GANHO_TRANCO = 6.f;
constexpr float INCLINA_FISICA = 3.f;  // inclinado 1 g: o rosto pesa ~30 (de 412) para o lado de baixo
bool tem_movimento = false;
bool gravidade_sempre = false;
double solto_ate = -1;

// shake() do editor: o aparelho de mentira pula para pontos sorteados, preso por uma mola.
struct {
    double ate = -1, prox = 0;
    float x = 0, y = 0, vx = 0, vy = 0, tx = 0, ty = 0;
} chacoalho;

float sortear_mais_menos() { return float(esp_random() >> 8) / 16777216.f - .5f; }

void chacoalhar(double agora) {
    chacoalho.ate = agora + 1.6;
    chacoalho.prox = 0;
}

// Calcula as forças deste quadro e passa para o animador.
void forcas_da_fisica(double agora, float dt) {
    using nebulosa::Fisica;
    bool chacoalhando = false;
    float gx = 0, gy = Fisica::GRAV, ax = 0, ay = 0, ix = 0, iy = 0;  // sem sensor: "baixo" é a base
    if (tem_movimento) {
        float peso[2], tranco[2], inclina[2];
        sensores::fisica(peso, tranco, inclina, chacoalhando);
        ix = -inclina[0] * Fisica::GRAV * INCLINA_FISICA;
        iy = inclina[1] * Fisica::GRAV * INCLINA_FISICA;
        // o sensor lê a reação ao peso (para cima); a tela do rosto tem y para baixo
        gx = -peso[0] * Fisica::GRAV;
        gy = peso[1] * Fisica::GRAV;
        ax = tranco[0] * Fisica::GRAV * GANHO_TRANCO;
        ay = -tranco[1] * Fisica::GRAV * GANHO_TRANCO;
    }
    // chacoalhar de mentira (o mesmo do editor)
    auto& d = chacoalho;
    if (agora < d.ate && agora > d.prox) {
        const float f = std::fmin(1.f, float(d.ate - agora) / .5f + .25f);
        d.tx = sortear_mais_menos() * 200 * f;
        d.ty = sortear_mais_menos() * 160 * f;
        d.prox = agora + .05 + (esp_random() % 70) / 1000.0;
    } else if (agora >= d.ate) {
        d.tx = d.ty = 0;
    }
    const float kd = 700, cd = 2 * std::sqrt(kd) * .45f;
    const float dax = kd * (d.tx - d.x) - cd * d.vx, day = kd * (d.ty - d.y) - cd * d.vy;
    d.vx += dax * dt, d.vy += day * dt;
    d.x += d.vx * dt, d.y += d.vy * dt;
    ax += dax, ay += day;

    // As peças se soltam só chacoalhando de verdade (vai e volta), não ao inclinar.
    if (chacoalhando || agora < d.ate) solto_ate = agora + .4;  // editor: até 0,4 s depois
    anim->sentir(gx, gy, ax, ay, gravidade_sempre || agora < solto_ate, ix, iy);
}

void ouviu(const char* texto) { ESP_LOGI("ouvidos", "%s", texto); }
void sentiu(const char* texto) { ESP_LOGI("movimento", "%s", texto); }

// Um gesto do acelerômetro vira um evento do comportamento.
void gesto(movimento::Gesto g, double agora) {
    switch (g) {
        case movimento::Gesto::Sacudiu: comp->evento(Evento::Tonto, agora); break;
        case movimento::Gesto::Caiu: comp->evento(Evento::Queda, agora); break;
        case movimento::Gesto::Batida: comp->evento(Evento::Cutucada, agora); break;
        case movimento::Gesto::Virou: comp->evento(Evento::Virado, agora); break;
        case movimento::Gesto::Nada: break;
    }
}

void estado(const Comportamento& c, const nebulosa::Animador& anim) {
    ESP_LOGI(TAG, "Estado: rosto %s | humor %.0f de 100 | saudade %s | irritacao %.1f | %s%s", B->poses[anim.pose()].id,
             c.humor(), c.com_saudade() ? "sim" : "nao", c.irritacao(), c.pose_fixa() ? "pose fixa" : "automatico",
             c.silencioso() ? " | silencioso" : "");
}

// Junta o que chega do monitor serial em linhas e executa os comandos.
void ler_comandos(double agora) {
    static char linha[64];
    static int n = 0;
    char buf[32];
    const int r = placa::ler_serial(buf, sizeof(buf));
    for (int i = 0; i < r; i++) {
        const char ch = buf[i];
        if (ch != '\r' && ch != '\n') {
            if (n < int(sizeof(linha)) - 1) linha[n++] = ch;
            continue;
        }
        if (n == 0) continue;
        linha[n] = 0;
        n = 0;
        char* cmd = linha;
        while (*cmd == ' ') cmd++;
        ESP_LOGI(TAG, "> %s", cmd);
        if (std::strncmp(cmd, "nascer", 6) == 0 && (cmd[6] == 0 || cmd[6] == ' ')) {
            comando_nascer(cmd + 6);
            continue;
        }
        Comportamento& c = *comp;
        nebulosa::Animador& anim = *::anim;
        if (std::strncmp(cmd, "pose", 4) == 0 && (cmd[4] == 0 || cmd[4] == ' ')) {
            char* nome = cmd + 4;
            while (*nome == ' ') nome++;
            if (*nome == 0) {
                listar_poses();
            } else if (std::strcmp(nome, "auto") == 0) {
                c.fixar_pose(-1);
                ESP_LOGI(TAG, "Pose automatica (comportamento ligado)");
            } else if (int p = anim.achar_pose(nome); p >= 0) {
                c.fixar_pose(p);
                ESP_LOGI(TAG, "Pose fixa: %s (%s). Para voltar: pose auto", B->poses[p].id, B->poses[p].nome);
            } else {
                ESP_LOGW(TAG, "Nao conheco a pose '%s'", nome);
                listar_poses();
            }
        } else if (std::strcmp(cmd, "cutucar") == 0) {
            c.evento(Evento::Cutucada, agora);
        } else if (std::strcmp(cmd, "carinho") == 0) {
            c.evento(Evento::Carinho, agora);
        } else if (std::strcmp(cmd, "chamar") == 0) {
            c.evento(Evento::Chamado, agora);
        } else if (std::strcmp(cmd, "tonto") == 0) {
            c.evento(Evento::Tonto, agora);
        } else if (std::strcmp(cmd, "barulho") == 0) {
            c.evento(Evento::Barulho, agora);
        } else if (std::strcmp(cmd, "sozinho") == 0) {
            c.fingir_sozinho(Comportamento::SOZINHO_ATE_SAUDADE, agora);
            ESP_LOGI(TAG, "Fingindo 3 h sem ninguem");
        } else if (std::strcmp(cmd, "movimento") == 0) {
            sensores::falar_numeros(!sensores::falando_numeros());
            ESP_LOGI(TAG, "Numeros do sensor a cada 0,5 s: %s", sensores::falando_numeros() ? "ligado" : "desligado");
        } else if (std::strcmp(cmd, "calibrar") == 0) {
            sensores::calibrar();
        } else if (std::strcmp(cmd, "cair") == 0) {
            gesto(movimento::Gesto::Caiu, agora);
        } else if (std::strcmp(cmd, "virar") == 0) {
            gesto(movimento::Gesto::Virou, agora);
        } else if (std::strcmp(cmd, "sacudir") == 0) {
            chacoalhar(agora);
            gesto(movimento::Gesto::Sacudiu, agora);
        } else if (std::strcmp(cmd, "chacoalhar") == 0) {
            chacoalhar(agora);
            c.evento(Evento::Barulho, agora);  // editor: chacoalhou = assustado
        } else if (std::strcmp(cmd, "gravidade") == 0) {
            gravidade_sempre = !gravidade_sempre;
            ESP_LOGI(TAG, "Gravidade: %s", gravidade_sempre ? "ligada (tudo solto, cai para o lado de baixo)"
                                                            : "desligada (so solta sacudindo)");
        } else if (std::strcmp(cmd, "dancar") == 0) {
            c.dancar(agora);
        } else if (std::strncmp(cmd, "som ", 4) == 0) {
            const char* nome = cmd + 4;
            bool achou = false;
            for (sons::Som s : {sons::Som::Jingle, sons::Som::Susto, sons::Som::Carinho, sons::Som::Danca})
                if (std::strcmp(nome, sons::nome(s)) == 0) {
                    audio::tocar(s);
                    achou = true;
                }
            if (!achou) ESP_LOGW(TAG, "Sons: jingle, susto, carinho, danca");
        } else if (std::strcmp(cmd, "ouvidos") == 0) {
            audio::falar_numeros(!audio::falando_numeros());
            ESP_LOGI(TAG, "Numeros dos ouvidos a cada 10 s: %s", audio::falando_numeros() ? "ligado" : "desligado");
        } else if (std::strcmp(cmd, "testar ouvidos") == 0) {
            ESP_LOGI(TAG, "Tocando a musica da danca com os ouvidos ligados: ele deve ouvir e dancar");
            audio::testar_ouvidos();
        } else if (std::strcmp(cmd, "estado") == 0) {
            estado(c, anim);
        } else if (std::strcmp(cmd, "ajuda") == 0) {
            ajuda();
        } else {
            ESP_LOGW(TAG, "Comando desconhecido '%s'", cmd);
            ajuda();
        }
    }
}

}  // namespace

extern "C" void app_main(void) {
    ESP_LOGI(TAG, "Astral Boy v2 - versao %s", esp_app_get_description()->version);
    placa::iniciar();

    const int w = placa::largura(), h = placa::altura();
    // O desenho fica na RAM interna (rápida): a faixa (~77 KB), a cena (lista de desenho do quadro)
    // e o animador. O quadro pronto vai para um de dois quadros inteiros na PSRAM (115 KB cada):
    // a tela recebe o quadro inteiro de uma vez enquanto o próximo é desenhado no outro. Mandar
    // faixa por faixa, enquanto desenha, deixava a tela meio quadro novo, meio velho por ~25 ms
    // (o "rasgo" quando o rosto mexe rápido).
    void* memoria = heap_caps_malloc(desenho::Quadro::bytes_necessarios(w, FAIXA), MALLOC_CAP_INTERNAL);
    uint16_t* envio[2];
    for (auto& e : envio)
        e = static_cast<uint16_t*>(
            heap_caps_aligned_alloc(64, w * h * sizeof(uint16_t), MALLOC_CAP_SPIRAM | MALLOC_CAP_DMA));
    void* cena_mem = heap_caps_malloc(sizeof(nebulosa::Cena), MALLOC_CAP_INTERNAL);
    anim_mem = heap_caps_malloc(sizeof(nebulosa::Animador), MALLOC_CAP_INTERNAL);
    comp_mem = heap_caps_malloc(sizeof(Comportamento), MALLOC_CAP_INTERNAL);
    // os dois lugares do bichinho (~30 KB cada): RAM interna se couber, senão a PSRAM
    for (auto& n : nascidos) {
        void* m = heap_caps_malloc(sizeof(nebulosa::Nascido), MALLOC_CAP_INTERNAL);
        if (!m) m = heap_caps_malloc(sizeof(nebulosa::Nascido), MALLOC_CAP_SPIRAM);
        n = static_cast<nebulosa::Nascido*>(m);
    }
    if (!memoria || !envio[0] || !envio[1] || !cena_mem || !anim_mem || !comp_mem || !nascidos[0] || !nascidos[1]) {
        ESP_LOGE(TAG, "Sem memoria para o desenho");
        return;
    }
    auto* cena = new (cena_mem) nebulosa::Cena();
    const desenho::Cantos cantos(w, h);  // cantos pretos calculados uma vez
    audio::iniciar(ouviu);
    tem_movimento = sensores::iniciar(sentiu);
    if (!tem_movimento) ESP_LOGW(TAG, "Sem o sensor de movimento: o resto funciona igual");
    const int64_t t_nascer = esp_timer_get_time();
    if (!nascer(CODIGO_PADRAO, nebulosa::achar_arquetipo(PACOTE, ARQUETIPO_PADRAO), EDICAO_PADRAO)) return;
    ESP_LOGI(TAG, "Sorteio feito em %.1f ms; RAM interna livre: %u KB", (esp_timer_get_time() - t_nascer) / 1000.f,
             unsigned(heap_caps_get_free_size(MALLOC_CAP_INTERNAL) / 1024));
    ajuda();
    audio::tocar(sons::Som::Jingle);  // v1: "tô pronto!"

    int quadros = 0, quadro_envio = 0;
    int64_t t_animar = 0, t_desenho = 0, t_espera = 0, t_cantos = 0, t_conversao = 0;
    const int64_t inicio = esp_timer_get_time();
    int64_t ultimo = inicio, ultimo_aviso = ultimo;
    bool avisou_estouro = false;
    while (true) {
        const int64_t t0 = esp_timer_get_time();
        const double agora = audio::agora();  // o mesmo relógio dos ouvidos
        ler_comandos(agora);
        for (audio::Ouvido o; audio::proximo(o);) {
            if (o.tipo == ouvidos::Ouviu::Susto)
                comp->evento(Evento::Barulho, agora);
            else if (o.tipo == ouvidos::Ouviu::Musica)
                comp->musica(o.bpm, o.batida, agora);
        }
        for (movimento::Gesto g; sensores::proximo(g);) gesto(g, agora);
        if (tem_movimento) {
            float ox, oy;
            sensores::olhar(ox, oy);
            comp->olhos_movimento(ox, oy);
        }
        comp->entradas(placa::toque(), placa::botao_boot(), agora);
        comp->passo(agora);
        forcas_da_fisica(agora, std::fmin(.05f, float(t0 - ultimo) / 1e6f));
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
            q.para_rgb565(envio[quadro_envio] + y0 * w);
            const int64_t te = esp_timer_get_time();
            t_cantos += tv - tc;
            t_conversao += te - tv;
        }
        const int64_t te = esp_timer_get_time();
        placa::enviar_faixa(0, h, envio[quadro_envio]);  // o quadro inteiro (espera o anterior terminar)
        espera += esp_timer_get_time() - te;
        quadro_envio ^= 1;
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
                     t_conversao / 1000.f / quadros, t_espera / 1000.f / quadros, B->poses[anim->pose()].id);
            quadros = 0;
            t_animar = t_desenho = t_espera = t_cantos = t_conversao = 0;
            ultimo_aviso = t2;
        }
        // 30 quadros por segundo: dorme o que sobrar (e sempre um pouco, para as outras tarefas)
        const int64_t sobra_us = QUADRO_US - (esp_timer_get_time() - t0);
        vTaskDelay(sobra_us >= 2000 ? pdMS_TO_TICKS(sobra_us / 1000) : 1);
    }
}
