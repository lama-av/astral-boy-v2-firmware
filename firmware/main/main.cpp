// Astral Boy v2 — Etapa 7: movimento
// Feature de teste (2.0.0-etapa.7.5): o BOOT só faz nascer um bichinho novo (segurar 0,6 s, o
// tempo do carinho); todo o resto é pelo toque. Ao ligar, volta o último (guardado na memória).
// Ver TESTE_NASCER_NO_BOOT.
// O acelerômetro (MPU6050) dá vida ao corpo do bichinho:
//   inclinar ou dar um tranco = os olhos escorregam para o lado de baixo e voltam ao meio;
//   sacudir demais = tonto; cair = susto; de cabeça para baixo por 1 s = confuso, e o rosto gira até
//   ficar de pé; tela contra a mesa = apaga; batidinha no aparelho = cutucada. Caminhar com ele não conta.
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
//   Botão BOOT: só faz nascer um bichinho novo (segurar 0,6 s; feature de teste). Chamado e tonto
//               ficam nos comandos `chamar` e `tonto` (e tonto também sacudindo).
//   Monitor serial: `ajuda` lista os comandos (cutucar, carinho, chamar, tonto, barulho,
//                   sozinho, estado, pose <nome>, pose auto; e da etapa 5: dancar,
//                   som <nome>, ouvidos, testar ouvidos; e da etapa 6: nascer).
// O rosto, o animador e o desenho em faixas são os da etapa 3.
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>

#include "animador.h"
#include "audio.h"
#include "comportamento.h"
#include "caminhada.h"
#include "constelacao.h"
#include "cristal.h"
#include "contratos.h"
#include "desenho.h"
#include "esp_app_desc.h"
#include "esp_heap_caps.h"
#include "esp_attr.h"
#include "esp_log.h"
#include "esp_mac.h"
#include "esp_random.h"
#include "nvs.h"
#include "nvs_flash.h"
#include "festa.h"
#include "fisica.h"
#include "hora.h"
#include "hora_conta.h"
#include "bateria_conta.h"
#include "bolha.h"
#include "brincadeira.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "pacote_teste.h"
#include "placa.h"
#include "radio.h"
#include "ronda.h"
#include "rosto.h"
#include "sensores.h"
#include "sorteio.h"
#include "telas.h"

namespace {

const char* TAG = "astral";
int FAIXA = 40;  // linhas por faixa (encolhe se a RAM interna não der, como na tela de 412)

// Os dois núcleos desenham juntos: este (núcleo 0) e a tarefa "desenho" no núcleo 1
// dividem as faixas, cada um com a sua memória de faixa. Na tela de 412 o desenho era o
// gargalo (~65 ms por quadro num núcleo só).
struct Trabalho {
    const desenho::Lista* lista = nullptr;
    const desenho::Cantos* cantos = nullptr;
    desenho::Cor fundo{0, 0, 0};
    uint16_t* destino = nullptr;
    int w = 0, h = 0;
    const uint16_t* girar = nullptr;  // em vez de desenhar, gira esta foto
    float angulo = 0;
    const telas::Pintor* rostinhos = nullptr;  // quem cola os rostinhos da Constelação, se houver
} trabalho;
void* memoria_ajudante = nullptr;
SemaphoreHandle_t comecar_ajudante, ajudante_pronto;

// Cada núcleo pega a próxima faixa livre até acabarem: quem tem menos outra coisa para fazer
// (na ws146c o núcleo 1 também copia o quadro para a tela) desenha mais faixas.
std::atomic<int> proxima_faixa{0};

void desenhar_faixas(const Trabalho& t, void* memoria) {
    for (int y0; (y0 = proxima_faixa.fetch_add(1) * FAIXA) < t.h;) {
        const int fh = t.h - y0 < FAIXA ? t.h - y0 : FAIXA;
        if (t.girar) {
            telas::girar(t.destino, t.girar, t.w, t.angulo, y0, y0 + fh);
            continue;
        }
        desenho::Quadro q(t.w, fh, memoria);
        q.definir_escala(t.w / 412.f);  // o editor desenha num quadrado de 412
        q.definir_faixa(y0, t.h);
        q.limpar(t.fundo);
        desenho::desenhar_lista(q, *t.lista);
        if (t.cantos) q.cantos_redondos(*t.cantos);
        q.para_rgb565(t.destino + y0 * t.w);
        if (t.rostinhos) t.rostinhos->colar(t.destino, y0, y0 + fh);
    }
}

void tarefa_ajudante(void*) {
    while (true) {
        xSemaphoreTake(comecar_ajudante, portMAX_DELAY);
        desenhar_faixas(trabalho, memoria_ajudante);
        xSemaphoreGive(ajudante_pronto);
    }
}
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

// ---- Feature de teste: bichinho novo segurando o BOOT ----
// Segurar o BOOT por SEGURAR_NASCER segundos (o mesmo tempo do carinho no toque), a qualquer
// hora, faz nascer um bichinho sorteado. O BOOT não faz mais nada: as interações são pelo toque.
// O bichinho atual fica guardado na memória do chip (área "nvs") e volta ao ligar.
// Qualquer troca pelo `nascer` também fica guardada. Só para teste: no lançamento o bichinho
// de cada toy é o nativo (hash do MAC + edição) e isto sai.
constexpr bool TESTE_NASCER_NO_BOOT = true;
constexpr double SEGURAR_NASCER = Comportamento::SEGURAR;
constexpr const char* MEMORIA_TESTE = "teste";  // nome da gaveta na memória

void guardar_bichinho(const nebulosa::Nascido& n) {
    // Gravar na flash trava a PSRAM por um instante; se a tela estiver recebendo o quadro de lá,
    // chega lixo (listras e tela esbranquiçada na ws146c). Espera o envio terminar antes.
    placa::esperar_envio();
    nvs_handle_t h;
    if (nvs_open(MEMORIA_TESTE, NVS_READWRITE, &h) != ESP_OK) return;
    bool ok = nvs_set_str(h, "codigo", n.codigo) == ESP_OK;
    ok &= nvs_set_str(h, "arquetipo", PACOTE.arquetipos[n.arquetipo].id) == ESP_OK;
    ok &= nvs_set_i32(h, "edicao", n.edicao) == ESP_OK;
    ok &= nvs_commit(h) == ESP_OK;
    nvs_close(h);
    if (!ok) ESP_LOGW(TAG, "Nao consegui guardar o bichinho na memoria");
}

// Lê o último bichinho guardado. false se não tem (primeira vez) ou se mudou o pacote.
bool lembrar_bichinho(char codigo[24], int& arquetipo, int& edicao) {
    nvs_handle_t h;
    if (nvs_open(MEMORIA_TESTE, NVS_READONLY, &h) != ESP_OK) return false;
    char arq[24];
    size_t tc = 24, ta = sizeof(arq);
    int32_t ed = 0;
    const bool ok = nvs_get_str(h, "codigo", codigo, &tc) == ESP_OK && nvs_get_str(h, "arquetipo", arq, &ta) == ESP_OK &&
                    nvs_get_i32(h, "edicao", &ed) == ESP_OK;
    nvs_close(h);
    if (!ok) return false;
    arquetipo = nebulosa::achar_arquetipo(PACOTE, arq);
    edicao = int(ed);
    return arquetipo >= 0;
}

// DNA sorteado: o MAC entra na semente (dois toys nunca sorteiam igual) junto com 64 bits
// aleatórios do hardware (não repete depois de reiniciar), como os ovos da Bíblia.
void sortear_codigo(char codigo[16]) {
    uint8_t mac[6] = {};
    esp_efuse_mac_get_default(mac);
    uint8_t semente[14];
    std::memcpy(semente, mac, 6);
    esp_fill_random(semente + 6, 8);
    contratos::codigo_do_dna(contratos::dobrar(contratos::misturar(semente, sizeof(semente))), codigo);
}

// Comando `nativo`: só mostra o código com que esta placa vai nascer no lançamento (contrato C1) e
// o id dela. Não troca o bichinho. A tentativa vem da bancada; até ela existir, vale 0.
void mostrar_nativo() {
    uint8_t mac[6] = {};
    if (esp_efuse_mac_get_default(mac) != ESP_OK) {
        ESP_LOGW(TAG, "Nao consegui ler o MAC da placa");
        return;
    }
    char petg[16], resina[16];
    contratos::codigo_do_dna(contratos::dna_nativo(mac, nebulosa::PETG, contratos::PACOTE_ED1, 0), petg);
    contratos::codigo_do_dna(contratos::dna_nativo(mac, nebulosa::RESINA, contratos::PACOTE_ED1, 0), resina);
    ESP_LOGI(TAG, "Nativo: MAC %02X:%02X:%02X:%02X:%02X:%02X | petg %s | resina %s | aparelho %08lX", mac[0], mac[1], mac[2],
             mac[3], mac[4], mac[5], petg, resina, (unsigned long)contratos::id_aparelho(mac));
}

// Faz o bichinho do código e troca o animador e o comportamento por novos.
// Silencioso (Eu -> Ajustes), guardado na flash.
bool silencioso = false;
int volume = 3;  // 1 a telas::VOLUMES
int firmeza = 1; // telas::Sobre::toque
bool encontros_ligados = true;

void aplicar_ajustes() {
    static constexpr float VOLUME[telas::VOLUMES] = {.12f, .27f, .49f, .7f, .95f};
    static constexpr float SEGURAR[telas::TOQUES] = {.4f, Comportamento::SEGURAR, .9f};
    audio::volume(VOLUME[volume - 1]);
    comp->silenciar(silencioso);
    comp->segurar_para_carinho(SEGURAR[firmeza]);
}

void lembrar_ajustes() {
    nvs_handle_t h;
    if (nvs_open("ajustes", NVS_READONLY, &h) != ESP_OK) return;
    uint8_t v = 0;
    if (nvs_get_u8(h, "silencioso", &v) == ESP_OK) silencioso = v != 0;
    if (nvs_get_u8(h, "volume", &v) == ESP_OK && v >= 1 && v <= telas::VOLUMES) volume = v;
    if (nvs_get_u8(h, "toque", &v) == ESP_OK && v < telas::TOQUES) firmeza = v;
    if (nvs_get_u8(h, "encontros", &v) == ESP_OK) encontros_ligados = v != 0;
    nvs_close(h);
}

void tocar(sons::Som s) {
    if (!silencioso) audio::tocar(s);
}

void mudar_ajuste(telas::Ajuste a) {
    using telas::Ajuste;
    if (a == Ajuste::N) return;
    if (a == Ajuste::Silencioso) silencioso = !silencioso;
    if (a == Ajuste::Volume) volume = volume % telas::VOLUMES + 1, silencioso = false;  // mexer no volume traz o som de volta
    if (a == Ajuste::Toque) firmeza = (firmeza + 1) % telas::TOQUES;
    if (a == Ajuste::Encontros) encontros_ligados = !encontros_ligados;
    aplicar_ajustes();
    placa::esperar_envio();  // gravar na flash para os dois núcleos por um instante
    nvs_handle_t h;
    bool ok = nvs_open("ajustes", NVS_READWRITE, &h) == ESP_OK;
    if (ok) {
        ok = nvs_set_u8(h, "silencioso", silencioso) == ESP_OK && nvs_set_u8(h, "volume", uint8_t(volume)) == ESP_OK &&
             nvs_set_u8(h, "toque", uint8_t(firmeza)) == ESP_OK &&
             nvs_set_u8(h, "encontros", encontros_ligados) == ESP_OK && nvs_commit(h) == ESP_OK;
        nvs_close(h);
    }
    ESP_LOGI(TAG, "Ajustes: silencioso %s, volume %d de %d, toque %d, encontros %s%s", silencioso ? "sim" : "nao", volume, telas::VOLUMES,
             firmeza, encontros_ligados ? "sim" : "nao", ok ? "" : " (nao gravou: volta ao ligar)");
    if (a == Ajuste::Silencioso || a == Ajuste::Volume) tocar(sons::Som::Carinho);  // para ouvir como ficou
}

// O aparelho de cabeça para baixo: a imagem e o toque giram junto. Os _teste são os comandos.
bool de_ponta = false;
bool virado_teste = false, mesa_teste = false;

bool nascer(const char* codigo, int arquetipo, int edicao) {
    // O sorteio mexe muito na PSRAM; com a tela recebendo o quadro de lá ao mesmo tempo, o envio
    // fica sem dados no meio (listras na ws146c). Espera o envio terminar antes.
    placa::esperar_envio();
    nebulosa::Nascido& n = *nascidos[atual ^ 1];
    if (const char* erro = nebulosa::nascer(PACOTE, codigo, arquetipo, edicao, n)) {
        ESP_LOGW(TAG, "Nao deu para nascer '%s': %s", codigo, erro);
        return false;
    }
    if (TESTE_NASCER_NO_BOOT) guardar_bichinho(n);
    atual ^= 1;
    B = &n.b;
    if (comp) comp->~Comportamento();
    if (anim) anim->~Animador();
    anim = new (anim_mem) nebulosa::Animador(*B, esp_random());
    comp = new (comp_mem) Comportamento(*anim, *B, avisar, esp_random());
    comp->ao_tocar(audio::tocar);
    aplicar_ajustes();
    contar_bichinho();
    return true;
}

// ---- Telas do dono (etapa 9): Constelação e Eu, com o dedo no vidro ou pelo monitor serial ----
telas::Navegador nav;
telas::Gestos gestos;
encontros::Brincadeira brinca;
telas::Pintor* pintor = nullptr;
// As "fotos" das duas telas de um swipe: a que sai e a que entra. O swipe só desliza as fotos.
uint16_t* foto[2] = {nullptr, nullptr};
// Cochilo: sem toque, movimento nem música por um tempo, a tela apaga. Só o toque acorda.
double cochila_s = 300;      // `cochilo <segundos>` muda, para testar
constexpr double DORME_S = 60;  // depois de apagar, fora do computador: sono leve
double leve_ate = -1;           // `leve <segundos>`: sono leve agora, até no computador
RTC_DATA_ATTR float tensao_antes = 0;  // a última conferida no sono dos 5%
bateria::Conta carga;
float bateria_teste = -1;     // `bateria <%>` finge uma carga, fora do USB
constexpr float MEXEU_G = .08f;
double mexeram_em = 0;
bool engolir_toque = false;  // o toque que acordou não cutuca
bool pedir_fundo = false;    // comando `fundo`
bool redesenhar = false;     // algo mudou numa tela parada
bool mostrar_teste = false;  // a Constelação mostra os 300 registros de mentira

// Sono profundo: só o PWR acorda, ou o tempo. Com 0, confere de tanto em tanto se ligaram o carregador.
[[noreturn]] void adormecer(int segundos) {
    hora::gravar();
    caminhada::guardar();
    tensao_antes = 0;
    placa::dormir(segundos);
}

void mostrar_idade() {
    const colecao::Colecao* c = constelacao::minha_colecao();
    const contratos::Registro* r = c ? c->em(constelacao::vaga_de(*nascidos[atual])) : nullptr;
    const int64_t s = r ? hora::idade(r->data, hora::utc()) : -1;
    if (s < 0) ESP_LOGI(TAG, "Idade: nao sei (%s)", !r ? "fora da Constelacao" : !hora::utc() ? "o toy nao sabe a hora" : "nasceu sem o toy saber a hora");
    else ESP_LOGI(TAG, "Idade: %d dias, %02d:%02d:%02d (%lld s)", int(s / 86400), int(s / 3600 % 24), int(s / 60 % 60), int(s % 60), (long long)s);
}

// A festa dos marcos. O que já foi comemorado fica na flash.
telas::Festas festas = {};
double festa_em = -1;
int festa_marco = 0;

void lembrar_festas() {
    nvs_handle_t h;
    if (nvs_open("festas", NVS_READONLY, &h) != ESP_OK) return;
    size_t n = sizeof(festas);
    if (nvs_get_blob(h, "feitas", &festas, &n) != ESP_OK || n != sizeof(festas)) festas = {};
    nvs_close(h);
}

void guardar_festas() {
    placa::esperar_envio();  // gravar na flash para os dois núcleos por um instante
    nvs_handle_t h;
    if (nvs_open("festas", NVS_READWRITE, &h) != ESP_OK) return;
    if (nvs_set_blob(h, "feitas", &festas, sizeof(festas)) != ESP_OK || nvs_commit(h) != ESP_OK)
        ESP_LOGW(TAG, "Nao guardou a festa");
    nvs_close(h);
}

void fazer_festa(int marco, double agora) {
    ESP_LOGI(TAG, "Festa dos %d dias", marco);
    festa_em = agora;
    festa_marco = marco;
    comp->evento(Evento::Marco, agora);
}

// O bichinho da tela chegou a um marco que ainda não comemorou?
void ver_marco(double agora) {
    const colecao::Colecao* c = constelacao::minha_colecao();
    const contratos::Registro* r = c ? c->em(constelacao::vaga_de(*nascidos[atual])) : nullptr;
    const int64_t s = r ? hora::idade(r->data, hora::utc()) : -1;
    const int marco = s < 0 ? 0 : telas::marco_de(s / 86400);
    if (!marco || !festas.fazer(r->dna, marco)) return;
    guardar_festas();
    fazer_festa(marco, agora);
}

const colecao::Colecao* colecao_na_tela() {
    return mostrar_teste ? constelacao::colecao_de_teste() : constelacao::minha_colecao();
}

const char* data_do_card(int vaga) {
    static char t[24];
    static const char* const MES[] = {"jan", "fev", "mar", "abr", "mai", "jun", "jul", "ago", "set", "out", "nov", "dez"};
    const colecao::Colecao* c = colecao_na_tela();
    const contratos::Registro* r = c ? c->em(vaga) : nullptr;
    tm d;
    t[0] = 0;
    if (r && hora::local_de(r->data, d)) std::snprintf(t, sizeof(t), "%d %s %d", d.tm_mday, MES[d.tm_mon], d.tm_year + 1900);
    return t;
}

void iniciar_telas() {
    const auto psram = [](size_t n) { return heap_caps_malloc(n, MALLOC_CAP_SPIRAM); };
    pintor = new telas::Pintor(PACOTE, placa::largura(), psram);
    for (auto& f : foto)
        f = static_cast<uint16_t*>(heap_caps_aligned_alloc(64, placa::largura() * placa::altura() * 2, MALLOC_CAP_SPIRAM));
    if (pintor->pronto() && foto[0] && foto[1]) return;
    ESP_LOGW(TAG, "Sem memoria para as telas: so o rosto");
    pintor = nullptr;
}

telas::Navegador::Contexto contexto() {
    const colecao::Colecao* c = colecao_na_tela();
    const int ativo = c ? telas::posicao_da_vaga(*c, c->ativo()) : -1;
    return {c ? c->quantos() : 0, ativo < 0 ? 0 : ativo, constelacao::proximo_meu(*nascidos[atual]),
            jornada::onde(caminhada::total()).signo};
}

// O bichinho que acabou de nascer entra na Constelação na hora, já com o rostinho pronto.
void entrar_na_constelacao() {
    const int64_t t = esp_timer_get_time();
    placa::esperar_envio();  // gravar na flash para os dois núcleos por um instante
    const int vaga = constelacao::guardar(*nascidos[atual]);
    if (vaga < 0) return;
    constelacao::ativar(vaga);
    if (pintor) pintor->preparar(*constelacao::minha_colecao()->em(vaga));
    ESP_LOGI(TAG, "Na Constelacao em %.0f ms", (esp_timer_get_time() - t) / 1000.f);
}

// Um bichinho guardado vira o rosto. O que estava na tela é guardado antes, para não se perder.
bool usar_rosto(int vaga, double agora) {
    const colecao::Colecao* c = constelacao::minha_colecao();
    const contratos::Registro* r = c ? c->em(vaga) : nullptr;
    if (!r || !(r->flags & contratos::MEU)) return false;
    const contratos::Registro novo = *r;
    placa::esperar_envio();  // gravar na flash para os dois núcleos por um instante
    if (constelacao::guardar(*nascidos[atual]) < 0) return false;
    char codigo[16];
    contratos::codigo_do_dna(novo.dna, codigo);
    if (!nascer(codigo, novo.arquetipo, novo.linha)) return false;
    if (!constelacao::ativar(vaga)) ESP_LOGW(TAG, "Trocou na tela, mas nao gravou qual e o ativo");
    comp->evento(Evento::Chamado, agora);
    return true;
}

// "Usar rosto" no card aberto.
void usar_card(double agora) {
    if (mostrar_teste) {
        ESP_LOGW(TAG, "Este e de mentira: nao vira rosto (tela teste volta para os seus)");
    } else if (usar_rosto(nav.lugar().card, agora)) {
        nav.ir(telas::Tela::Rosto, agora);
    } else {
        ESP_LOGW(TAG, "Abra antes o card de um bichinho seu (tela constelacao, depois card)");
    }
}

// O card do rosto que está no centro da Constelação.
void abrir_card(double agora) {
    const colecao::Colecao* c = colecao_na_tela();
    const int vaga = c ? telas::vaga_na_posicao(*c, nav.lugar().foco) : -1;
    if (vaga >= 0) nav.abrir_card(vaga, agora);
}

void mover_camera(int direcao, double agora) {
    const colecao::Colecao* c = colecao_na_tela();
    nav.mover(direcao, c ? c->quantos() : 0, agora);
}

// Teste do "fantasma": tela cinza lisa, sem nada do bichinho. Se ele ainda aparecer ali, a marca
// está no vidro, não no desenho. No meio, um chiado em que cada ponto alterna com o seu oposto.
void testar_vidro() {
    const size_t n = size_t(placa::largura()) * placa::altura();
    const auto cinza = [&](const char* quando) {
        for (size_t i = 0; i < n; i++) foto[0][i] = 0x1084;  // cinza médio, bytes trocados
        placa::enviar_quadro(foto[0]);
        ESP_LOGI(TAG, "Vidro: cinza liso por 8 s (%s). Da para ver o bichinho?", quando);
        vTaskDelay(pdMS_TO_TICKS(8000));
    };
    cinza("antes");
    ESP_LOGI(TAG, "Vidro: chiado por 20 s");
    const int64_t fim = esp_timer_get_time() + 20000000;
    for (int k = 0; esp_timer_get_time() < fim; k++) {
        if (k % 16 == 0) {
            esp_fill_random(foto[0], n * 2);
            for (size_t i = 0; i < n; i++) foto[1][i] = uint16_t(~foto[0][i]);
        }
        placa::enviar_quadro(foto[k & 1]);
        vTaskDelay(1);
    }
    cinza("depois");
    ESP_LOGI(TAG, "Vidro: fim");
}

// Limpeza longa do fantasma: cada ponto pula entre preto e branco, sempre metade do tempo em cada um.
// Acaba num cinza-escuro liso, que fica até um toque: marca que aparecer ali está no vidro.
void limpar_vidro(int minutos) {
    const size_t n = size_t(placa::largura()) * placa::altura();
    int px, py;
    ESP_LOGI(TAG, "Limpar: %d min de chiado (segurar o dedo na tela pula para o cinza)", minutos);
    const int64_t ini = esp_timer_get_time(), fim = ini + int64_t(minutos) * 60000000;
    for (int k = 0, dito = 0, dedo = 0; esp_timer_get_time() < fim && dedo < 20; k++) {
        if (k % 16 == 0) {
            uint32_t r = 0;
            for (size_t i = 0; i < n; i++, r >>= 1) {
                if (i % 32 == 0) r = esp_random();
                foto[0][i] = r & 1 ? 0xFFFF : 0;
                foto[1][i] = uint16_t(~foto[0][i]);
            }
        }
        placa::enviar_quadro(foto[k & 1]);
        dedo = placa::toque(px, py) ? dedo + 1 : 0;
        if (const int m = int((esp_timer_get_time() - ini) / 60000000); m > dito)
            ESP_LOGI(TAG, "Limpar: %d de %d min", dito = m, minutos);
        vTaskDelay(1);
    }
    for (size_t i = 0; i < n; i++) foto[0][i] = 0x0421;  // cinza-escuro, bytes trocados
    placa::enviar_quadro(foto[0]);
    ESP_LOGI(TAG, "Limpar: cinza-escuro liso. Da para ver o bichinho? Toque na tela para sair.");
    while (placa::toque(px, py)) vTaskDelay(pdMS_TO_TICKS(50));
    while (!placa::toque(px, py)) vTaskDelay(pdMS_TO_TICKS(50));
    while (placa::toque(px, py)) vTaskDelay(pdMS_TO_TICKS(50));
    ESP_LOGI(TAG, "Limpar: fim");
}

// ---- Cristais ----
double abrindo_em = -1;   // o cristal do centro está despertando
bool ja_nasceu = false;   // o clarão já virou o card
double aro_ate = -1;      // teste: mostra o aro no rosto como se estivesse andando

void abrir_cristal(double agora) {
    const int i = caminhada::cristais().centro(caminhada::total());
    if (abrindo_em >= 0 || nav.em_troca() || i < 0 || nav.lugar().tela != telas::Tela::Cristais) return;
    if (!caminhada::cristais().cheio(i)) {
        ESP_LOGI(TAG, "O cristal %d ainda esta enchendo", i + 1);
        return;
    }
    abrindo_em = agora;
    ja_nasceu = false;
}

// No branco do clarão: quem nasce sai do segredo do aparelho e do número do cristal, então uma queda
// de energia no meio não muda nada. O raro é o melhor de 3 sorteios, e o lendário, o melhor de 8.
void despertar(double agora) {
    ja_nasceu = true;
    const int i = caminhada::cristais().centro(caminhada::total());
    uint8_t mac[6] = {};
    esp_efuse_mac_get_default(mac);
    nebulosa::Nascido& n = *nascidos[atual ^ 1];  // o lugar que está livre
    const int tentativas = jornada::cristal(i).tipo == jornada::Essencia::Comum ? 1 : jornada::cristal(i).tipo == jornada::Essencia::Rara ? 3 : 8;
    const int edicao = nascidos[atual]->edicao;
    const uint64_t segredo = caminhada::cristais().guardado().segredo;
    const auto tentar = [&](int k) {
        const uint64_t sorte = contratos::fmix64(segredo + uint64_t(k));
        const uint32_t dna = contratos::dna_ovo(mac, contratos::PACOTE_ED1, uint16_t(i), sorte);
        char codigo[16];
        contratos::codigo_do_dna(dna, codigo);
        const int arq = int(contratos::fmix64(sorte ^ dna) % uint64_t(PACOTE.n_arquetipos));
        return !nebulosa::nascer(PACOTE, codigo, arq, edicao, n);
    };
    placa::esperar_envio();
    int melhor = -1, nivel = -1;
    for (int k = 0; k < tentativas; k++)
        if (tentar(k) && n.nivel > nivel) melhor = k, nivel = n.nivel;
    const int vaga = melhor >= 0 && tentar(melhor) ? constelacao::guardar(n) : -1;
    if (vaga < 0) {  // o cristal continua na mão
        ESP_LOGW(TAG, "O cristal %d nao abriu: colecao cheia ou memoria com problema", i + 1);
        return;
    }
    caminhada::abriu_cristal(i);
    const colecao::Colecao* c = constelacao::minha_colecao();
    mostrar_teste = false;
    telas::Lugar l;
    l.tela = telas::Tela::Constelacao;
    l.foco = telas::posicao_da_vaga(*c, vaga);
    l.card = vaga;
    nav.pular(l, agora);
    pintor->preparar(*c->em(vaga));
    pintor->card(c, vaga, "");
    pintor->preparar_um();  // o rosto grande do card
    tocar(sons::Som::Jingle);
    ESP_LOGI(TAG, "Do cristal %d despertou %s, nivel %s", i + 1, n.codigo, nebulosa::nome_nivel(n.nivel));
}

// Só entra no signo atual e nos completos.
void entrar_no_signo(int s, double agora) {
    if (s <= jornada::onde(caminhada::total()).signo) {
        nav.abrir_signo(s, agora);
        return;
    }
    ESP_LOGI(TAG, "Signo %d bloqueado", s + 1);
    if (nav.lugar().signo == telas::RODA) nav.negar(agora);
}

// O dedo no vidro. Devolve true se ele está fazendo carinho no bichinho.
bool dedo(double agora) {
    using telas::Tela;
    using Tipo = telas::Gestos::Tipo;
    int px = 0, py = 0;
    bool encostou = placa::toque(px, py);
    if (encostou) mexeram_em = agora;
    if (!encostou) engolir_toque = false;
    if (engolir_toque) encostou = false;
    if (de_ponta) px = placa::largura() - 1 - px, py = placa::altura() - 1 - py;
    const float e = 412.f / placa::largura();
    const telas::Lugar onde = nav.lugar();
    const auto g = gestos.passo(encostou, px * e, py * e, agora,
                                onde.tela == Tela::Rosto ? telas::Gestos::Modo::Rosto
                                : onde.tela == Tela::Constelacao && onde.card < 0 ? telas::Gestos::Modo::Mapa
                                : onde.tela == Tela::Astrolabio && onde.signo == telas::RODA ? telas::Gestos::Modo::Roda
                                                                                  : telas::Gestos::Modo::Livre,
                                nav.em_troca());
    if (!pintor) return encostou;
    if (abrindo_em >= 0) {  // despertando: o dedo espera
        nav.mexeu(agora);
        return false;
    }
    if (encostou) nav.mexeu(agora);
    switch (g.tipo) {
        case Tipo::Comecou: {
            static const char* const D[] = {"", "esquerda", "direita", "cima", "baixo"};
            if (nav.comecar(g.dir, contexto(), agora)) ESP_LOGI(TAG, "Swipe para %s (%d, %d)", D[int(g.dir)], px, py);
            break;
        }
        case Tipo::Arrastou: nav.arrastar(g.valor, agora); break;
        case Tipo::Soltou: nav.soltar(g.valor, agora); break;
        case Tipo::Tocou:
            ESP_LOGI(TAG, "Toque em (%.0f, %.0f)", g.x, g.y);
            if (onde.tela == Tela::Rosto) {
                if (brinca.na_tela()) break;
                comp->evento(Evento::Cutucada, agora);
            } else if (onde.tela == Tela::Relogio) {
                nav.ir(Tela::Rosto, agora);
            } else if (onde.tela == Tela::Eu) {
                if (telas::Parte(onde.parte) == telas::Parte::Ajustes) {
                    mudar_ajuste(telas::ajuste_em(g.x, g.y));
                    redesenhar = true;
                }
            } else if (onde.tela == Tela::Cristais) {
                int q[jornada::NA_TELA];
                const int n = caminhada::cristais().lista(caminhada::total(), q), k = telas::cristal_em(g.x, g.y, n);
                if (k == telas::NO_CENTRO) abrir_cristal(agora);
                else if (k >= 0) caminhada::escolher_cristal(q[k]), redesenhar = true;
            } else if (onde.tela == Tela::Astrolabio) {
                const int casa = onde.signo == telas::RODA ? telas::casa_em(g.x, g.y) : -1;
                if (onde.signo != telas::RODA) nav.abrir_signo(telas::RODA, agora);
                else if (casa == 0) entrar_no_signo(onde.foco, agora);
                else if (casa > 0) nav.girar_ate((onde.foco + casa) % telas::RODA, agora);
            } else if (onde.tela == Tela::Constelacao) {
                const int lugar = onde.card < 0 ? telas::lugar_em(g.x, g.y) : -1;
                if (lugar == 0) abrir_card(agora);
                else if (lugar > 0) mover_camera(lugar - 1, agora);
                else if (onde.card < 0) break;
                else if (telas::no_usar_rosto(g.x, g.y)) usar_card(agora);
                else nav.fechar_card(agora);
            }
            break;
        case Tipo::Apontou:
            ESP_LOGI(TAG, "Camera para a direcao %d", g.vizinho);
            mover_camera(g.vizinho, agora);
            break;
        case Tipo::Girou:
            nav.girar(g.valor, agora);
            redesenhar = true;
            break;
        case Tipo::Largou:
            nav.largar(g.valor, agora);
            ESP_LOGI(TAG, "Roleta: parou no signo %d", nav.lugar().foco + 1);
            break;
        case Tipo::Nada: break;
    }
    return g.carinho;
}

// ---- Encontros ----
constexpr double CARTAO_S = 2;      // de quanto em quanto tempo manda o cartão, com uma folga sorteada
constexpr double PARADO_S = 5;      // parado este tempo e mexido de novo = pegaram o aparelho
constexpr double CARTAO_PERTO_S = .5;  // com alguém por perto, para saber logo se encostaram
bool falar_radio = false;           // comando `radio`
bool tela_acesa = true;
encontros::Ronda ronda;             // os encontros dormindo
bool radio_dorme = false;
float oi_ms = 0;                    // quanto durou o último "oi"

// O rosto do amigo na brincadeira. Nasce do cartão dele, como as cartas cinza, e nunca é guardado como rosto.
struct Amigo {
    nebulosa::Nascido* n = nullptr;
    nebulosa::Cena* cena = nullptr;
    void* anim_mem = nullptr;
    nebulosa::Animador* anim = nullptr;
} amigo;

bool preparar_amigo() {
    if (!amigo.n) {
        amigo.n = static_cast<nebulosa::Nascido*>(heap_caps_malloc(sizeof(nebulosa::Nascido), MALLOC_CAP_SPIRAM));
        void* c = heap_caps_malloc(sizeof(nebulosa::Cena), MALLOC_CAP_SPIRAM);
        if (c) amigo.cena = new (c) nebulosa::Cena();
        amigo.anim_mem = heap_caps_malloc(sizeof(nebulosa::Animador), MALLOC_CAP_INTERNAL);
    }
    if (!amigo.n || !amigo.cena || !amigo.anim_mem) return false;
    const encontros::Cartao& c = brinca.cartao();
    char codigo[16];
    contratos::codigo_do_dna(c.dna, codigo);
    if (nebulosa::nascer(PACOTE, codigo, c.arquetipo, c.linha, *amigo.n)) return false;
    amigo.anim = new (amigo.anim_mem) nebulosa::Animador(amigo.n->b, esp_random());
    return true;
}

// Um dos dois faz o que a coreografia manda.
void atuar(nebulosa::Animador& a, const encontros::Instante::Ator& ator, double t) {
    const int pose = std::max(0, a.achar_pose(ator.pose));
    if (pose != a.pose()) a.escolher_pose(pose);
    if (ator.danca) a.dancar(sons::DANCA_BPM, a.tempo() + float(1.05 - t), 1);  // a música começa em t = 1
    else {
        if (a.dancando()) a.parar_danca();
        a.olhar_para(ator.ox, ator.oy, .3f);
    }
}
bool tem_novidade = false;          // encontrou alguém e ainda não contou
Evento novidade = Evento::Conheceu;

void chegou_cartao(const encontros::Cartao& c, uint32_t origem) {
    using encontros::Resultado;
    const Resultado r = constelacao::encontrar(c, origem);
    if (r == Resultado::Nada) return;
    char codigo[16];
    contratos::codigo_do_dna(c.dna, codigo);
    static const char* const O_QUE[] = {"", "carta nova na Constelacao", "reencontro", "a Constelacao esta cheia", "nao gravou", "agora sei o dia"};
    ESP_LOGI(TAG, "Encontro: %s, aparelho %08lX: %s", codigo, (unsigned long)origem, O_QUE[int(r)]);
    if (r != Resultado::Novo && r != Resultado::Reencontro) return;
    if (!tem_novidade || r == Resultado::Novo) novidade = r == Resultado::Novo ? Evento::Conheceu : Evento::Reviu;
    tem_novidade = true;
    redesenhar = true;
}

bool pode_encontrar() { return encontros_ligados && !comp->com_fome(); }  // bateria baixa: pausa

// Todo passo, com a tela acesa ou apagada.
void cuidar_dos_encontros(double agora) {
    radio::ligar(pode_encontrar() && !radio_dorme);
    static double prox = 0;
    const double cada = brinca.alguem_perto(agora) ? CARTAO_PERTO_S : CARTAO_S;
    if (prox > agora + cada * 1.25) prox = agora;
    if (encontros::Cartao c; radio::ligado() && agora >= prox && constelacao::cartao_de(*nascidos[atual], c)) {
        prox = agora + cada * (.75 + (esp_random() % 1000) / 2000.);
        radio::meu_cartao(c);
        radio::mandar(c);
    }
    using Fase = encontros::Brincadeira::Fase;
    static Fase antes = Fase::Livre;
    brinca.passo(radio::ligado() && pintor && tela_acesa && !nav.em_troca() && nav.lugar().tela == telas::Tela::Rosto &&
                     festa_em < 0 && !comp->pose_fixa() && !comp->com_fome(),
                 agora);
    if (encontros::Recado r; brinca.mandar(r, agora)) radio::mandar(r);
    if (const Fase f = brinca.fase(); f != antes) {
        if (f == Fase::Brincando)
            ESP_LOGI(TAG, "Brincadeira: %s com %08lX (%.0f dBm), %s", encontros::nome(brinca.jogo()), (unsigned long)brinca.origem(),
                     brinca.sinal(), brinca.conduz() ? "eu conduzo" : "ele conduz");
        if (f == Fase::Saindo) {
            ESP_LOGI(TAG, "Brincadeira: %s aos %.1f s (%.0f dBm)", brinca.foi_ate_o_fim() ? "fim" : "tchau", brinca.tempo(agora),
                     brinca.sinal());
            if (brinca.jogo() == encontros::Jogo::Danca) audio::calar();
        }
        if (antes == Fase::Saindo) comp->evento(brinca.foi_ate_o_fim() ? Evento::Brincou : Evento::Tchau, agora);
        antes = f;
    }
    if (brinca.na_tela()) mexeram_em = agora;
    if (nav.em_troca()) return;  // gravar na flash travaria o swipe; a fila espera
    for (radio::Chegou c; radio::proximo(c);) {
        if (c.e_recado) {
            brinca.recado(c.recado, c.origem, c.sinal, agora);
            continue;
        }
        brinca.ouviu(c.origem, c.cartao, c.sinal, agora);
        if (falar_radio) ESP_LOGI(TAG, "Radio: ouviu %08lX a %d dBm", (unsigned long)c.origem, c.sinal);
        chegou_cartao(c.cartao, c.origem);
    }
}

double sorte() { return (esp_random() >> 8) / 16777216.; }

// O "oi" de quem dorme. A resposta, se vier, espera na fila até o próximo passo.
void dar_oi(double agora) {
    encontros::Cartao c;
    if (!pode_encontrar() || !ronda.hora_do_oi(agora, sorte()) || !constelacao::cartao_de(*nascidos[atual], c)) return;
    oi_ms = radio::oi(c);
}

// Ao pegar o aparelho depois de um encontro, ele conta.
void contar_novidade(bool mexendo, double agora) {
    static double mexeu = 0, contar_em = -1;
    if (mexendo) {
        if (tem_novidade && contar_em < 0 && agora - mexeu > PARADO_S) contar_em = agora + 1;
        mexeu = agora;
    }
    if (contar_em < 0 || agora < contar_em || nav.lugar().tela != telas::Tela::Rosto || nav.em_troca() || brinca.na_tela()) return;
    contar_em = -1;
    tem_novidade = false;
    comp->evento(novidade, agora);
}

// encontrar = alguém de mentira; encontrar <código> = esse, sempre do mesmo aparelho de mentira.
void encontrar_de_mentira(const char* codigo) {
    encontros::Cartao c;
    char sorteado[16], hex[9];
    if (!*codigo) sortear_codigo(sorteado), codigo = sorteado;
    if (!nebulosa::ler_codigo(codigo, hex)) {
        ESP_LOGW(TAG, "Codigo invalido: %s", codigo);
        return;
    }
    c.dna = uint32_t(std::strtoul(hex, nullptr, 16));
    c.arquetipo = uint8_t(c.dna % uint32_t(PACOTE.n_arquetipos));
    chegou_cartao(c, 0xFA15A);
}

// true se o comando era das telas.
bool comando_telas(const char* cmd, double agora) {
    using telas::Dir;
    using telas::Tela;
    int n = 0;
    const auto e = [&](const char* s) { return std::strcmp(cmd, s) == 0; };
    if (e("tela rosto")) nav.ir(Tela::Rosto, agora);
    else if (e("tela constelacao")) nav.ir(Tela::Constelacao, agora, contexto().foco);
    else if (e("tela jornada")) nav.ir(Tela::Astrolabio, agora, contexto().signo);
    else if (e("tela cristais")) nav.ir(Tela::Cristais, agora);
    else if (e("tela eu")) nav.ir(Tela::Eu, agora);
    else if (e("tela relogio")) nav.ir(Tela::Relogio, agora);
    else if (e("silencioso")) mudar_ajuste(telas::Ajuste::Silencioso), redesenhar = true;
    else if (e("volume")) mudar_ajuste(telas::Ajuste::Volume), redesenhar = true;
    else if (e("toque")) mudar_ajuste(telas::Ajuste::Toque), redesenhar = true;
    else if (e("encontros")) mudar_ajuste(telas::Ajuste::Encontros), redesenhar = true;
    else if (e("encontrar")) encontrar_de_mentira("");
    else if (std::strncmp(cmd, "encontrar ", 10) == 0) encontrar_de_mentira(cmd + 10);
    else if (e("brincar") || std::sscanf(cmd, "brincar %d", &n) == 1) {
        if (n >= 0 && n < int(encontros::Jogo::N)) {
            ESP_LOGI(TAG, "Brincar: %s (so se o outro estiver encostado; sinal %.0f dBm)", encontros::nome(encontros::Jogo(n)), brinca.sinal());
            brinca.pedir(encontros::Jogo(n), agora);
        }
    }
    else if (std::sscanf(cmd, "ronda %d", &n) == 1 && n >= 20) {
        ronda.cada = n;
        ESP_LOGI(TAG, "Ronda: dormindo, escuta a cada %d s (o normal e 600)", n);
    }
    else if (e("radio")) {
        falar_radio = !falar_radio;
        const radio::Conta k = radio::conta();
        ESP_LOGI(TAG, "Radio %s | mandou %u (falhou %u) | ouviu %u cartoes, %u estranhos | contar cada um: %s | RAM interna %u KB",
                 radio::ligado() ? "ligado" : "desligado", k.mandou, k.falhou, k.ouviu, k.estranhos, falar_radio ? "sim" : "nao",
                 unsigned(heap_caps_get_free_size(MALLOC_CAP_INTERNAL) / 1024));
        ESP_LOGI(TAG, "Radio dormindo: %u ois (o ultimo levou %.0f ms) | respondeu a %u", k.ois, oi_ms, k.respostas);
    }
    else if (std::sscanf(cmd, "signo %d", &n) == 1 && n >= 0 && n <= telas::RODA) {
        if (nav.lugar().tela != Tela::Astrolabio) ESP_LOGW(TAG, "Abra antes a tela jornada");
        else if (n) entrar_no_signo(n - 1, agora);
        else nav.abrir_signo(telas::RODA, agora);
    }
    else if (std::sscanf(cmd, "girar %d", &n) == 1 && n > -100 && n < 100) {
        if (nav.lugar().signo != telas::RODA) ESP_LOGW(TAG, "Abra antes a roda (tela jornada, depois signo 0)");
        else nav.girar_ate(((nav.lugar().foco - n) % telas::RODA + telas::RODA) % telas::RODA, agora);
    }
    else if (e("despertar")) abrir_cristal(agora);
    else if (std::sscanf(cmd, "cristal %d", &n) == 1 && n > 0) {
        int q[jornada::NA_TELA];
        if (n > caminhada::cristais().lista(caminhada::total(), q)) ESP_LOGW(TAG, "Nao tem esse na fileira");
        else caminhada::escolher_cristal(q[n - 1]), redesenhar = true;
    }
    else if (e("aro")) aro_ate = agora + 5;
    else if (e("passos")) caminhada::relatar();
    else if (std::sscanf(cmd, "passos %d", &n) == 1) caminhada::somar(n), redesenhar = true;
    else if (e("mesa")) mesa_teste = !mesa_teste;
    else if (e("hora")) hora::comando("");
    else if (std::strncmp(cmd, "hora ", 5) == 0) hora::comando(cmd + 5);
    else if (e("swipe esquerda")) nav.passar(Dir::Esquerda, contexto(), agora);
    else if (e("swipe direita")) nav.passar(Dir::Direita, contexto(), agora);
    else if (e("swipe cima")) nav.passar(Dir::Cima, contexto(), agora);
    else if (e("swipe baixo")) nav.passar(Dir::Baixo, contexto(), agora);
    else if (std::sscanf(cmd, "camera %d", &n) == 1 && n >= 0 && n < 6) mover_camera(n, agora);
    else if (e("card")) abrir_card(agora);
    else if (std::sscanf(cmd, "cochilo %d", &n) == 1 && n > 0) cochila_s = n;
    else if (e("perifericos")) {
        char t[160];
        placa::listar_i2c(t, sizeof(t));
        const placa::Shield& s = placa::shield();
        ESP_LOGI(TAG, "Perifericos do shield: %s%s%s", s.luz ? "VCNL4040 (luz) " : "", s.vibra ? "DRV2605L (vibracao)" : "",
                 s.algum() ? "" : "nenhum");
        ESP_LOGI(TAG, "I2C respondeu:%s", t);
    }
    else if (e("idade")) mostrar_idade();
    else if (e("marco limpar")) {
        festas = {};
        guardar_festas();
        ESP_LOGI(TAG, "Nenhuma festa foi feita ainda");
    }
    else if (std::sscanf(cmd, "marco %d", &n) == 1 && telas::marco_de(n) == n && n) {
        nav.ir(Tela::Rosto, agora);
        fazer_festa(n, agora);
    }
    else if (std::sscanf(cmd, "leve %d", &n) == 1 && n > 0) leve_ate = agora + n;
    else if (e("leve")) ESP_LOGI(TAG, "%s", placa::ultimo_cochilo());
    else if (e("dormir")) adormecer(0);
    else if (std::sscanf(cmd, "dormir %d", &n) == 1 && n > 0) adormecer(n);
    else if (e("bateria")) {
        if (!carga.tem()) ESP_LOGI(TAG, "Bateria: sem leitura");
        else ESP_LOGI(TAG, "Bateria: %.2f V, uns %.0f%% | %s", carga.volts(), carga.porcento(),
                      placa::no_computador() ? "no computador (esta e a tensao de carga)" : "fora do computador");
    }
    else if (std::sscanf(cmd, "bateria %d", &n) == 1) {
        bateria_teste = n;
        ESP_LOGI(TAG, "Bateria: fingindo %d%% (bateria -1 = volta ao normal)", n);
    }
    else if (e("fundo")) pedir_fundo = true;
    else if (e("vidro")) {
        if (!pintor || nav.em_troca() || nav.lugar().tela != Tela::Rosto) ESP_LOGW(TAG, "Volte antes ao rosto (tela rosto)");
        else testar_vidro();
    }
    else if (e("limpar") || std::sscanf(cmd, "limpar %d", &n) == 1) {
        if (!pintor || nav.em_troca() || nav.lugar().tela != Tela::Rosto) ESP_LOGW(TAG, "Volte antes ao rosto (tela rosto)");
        else limpar_vidro(n >= 0 && n <= 240 && !e("limpar") ? n : 30);
    }
    else if (e("usar")) usar_card(agora);
    else if (e("tela fica")) {
        nav.segurar(!nav.presa());
        nav.mexeu(agora);
        ESP_LOGI(TAG, "Voltar sozinho ao rosto em 8 s: %s", nav.presa() ? "desligado" : "ligado");
    } else if (e("tela teste")) {
        if (nav.em_troca() || nav.lugar().tela != Tela::Rosto) {
            ESP_LOGW(TAG, "Volte antes ao rosto (tela rosto)");
        } else {
            mostrar_teste = !mostrar_teste;
            ESP_LOGI(TAG, "Constelacao: %s", mostrar_teste ? "bichinhos de mentira" : "os seus bichinhos");
        }
    } else if (e("tela")) {
        const telas::Lugar& l = nav.lugar();
        ESP_LOGI(TAG, "Tela %s | foco %d | card %d | parte %d", telas::nome(l.tela), l.foco, l.card, l.parte + 1);
        ESP_LOGI(TAG, "tela rosto | constelacao | jornada | cristais | eu | relogio | fica | teste; hora; swipe esquerda | direita | cima | baixo; "
                      "camera <0 a 5>; card; usar; vidro; limpar <minutos>; fundo; silencioso; volume; toque; encontros; encontrar <codigo>; brincar <0 a 3>; radio; ronda <segundos>; passos [quantos]; signo <0 a 12>; girar <casas>; cristal <n>; despertar; aro; mesa; perifericos; idade; marco 7 | 30 | 100; cochilo <segundos>; leve <segundos>; bateria; dormir <segundos>");
    } else return false;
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
        ESP_LOGI(TAG, "Para trocar: nascer <codigo> [arquetipo] [edicao] | nascer novo (DNA sorteado) | "
                      "nascer padrao (%s)", CODIGO_PADRAO);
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
        sortear_codigo(codigo);
    else if (std::strcmp(tok[0], "padrao") == 0) {
        std::snprintf(codigo, sizeof(codigo), "%s", CODIGO_PADRAO);
        if (k == 1) arq = nebulosa::achar_arquetipo(PACOTE, ARQUETIPO_PADRAO), ed = EDICAO_PADRAO;
    } else
        std::snprintf(codigo, sizeof(codigo), "%s", tok[0]);
    if (nascer(codigo, arq, ed) && std::strcmp(tok[0], "padrao") != 0) entrar_na_constelacao();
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
    ESP_LOGI(TAG, "Bichinho: nascer (mostra) | nascer <codigo> [arquetipo] [edicao] | nascer novo | nascer padrao | nativo (o codigo desta placa) | colecao%s",
             TESTE_NASCER_NO_BOOT ? " | segurar o BOOT = bichinho novo" : "");
    ESP_LOGI(TAG, "Movimento: movimento (numeros do sensor) | calibrar | cair | virar | levantar | ociosa | sacudir | chacoalhar | "
                  "gravidade");
    listar_poses();
}

// ---- Física do rosto ----
// O tranco de verdade (em g) vezes este ganho vira força no rosto. 1 seria a mesma escala da
// gravidade do editor (1 g = 1800); o "Chacoalhar" do editor é bem mais forte que uma mão.
constexpr float GANHO_TRANCO = 9.f;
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
        if (de_ponta)
            for (int i = 0; i < 2; i++) peso[i] = -peso[i], tranco[i] = -tranco[i], inclina[i] = -inclina[i];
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
    if (chacoalhando || agora < d.ate) solto_ate = agora + .6;  // editor: até 0,4 s depois
    anim->sentir(gx, gy, ax, ay, gravidade_sempre || agora < solto_ate, ix, iy);
}

void ouviu(const char* texto) { ESP_LOGI("ouvidos", "%s", texto); }
void sentiu(const char* texto) { ESP_LOGI("movimento", "%s", texto); }

// Um gesto do acelerômetro vira um evento do comportamento.
void gesto(movimento::Gesto g, double agora) {
    if (brinca.na_tela()) return;
    switch (g) {
        case movimento::Gesto::Sacudiu: comp->evento(Evento::Tonto, agora); break;
        case movimento::Gesto::Caiu: comp->evento(Evento::Queda, agora); break;
        case movimento::Gesto::Batida: comp->evento(Evento::Cutucada, agora); break;
        case movimento::Gesto::Virou: comp->evento(Evento::Virado, agora); break;
        case movimento::Gesto::Levantou: {  // mostra a hora, se o toy souber e estiver no rosto
            tm d;
            if (nav.lugar().tela == telas::Tela::Rosto && !nav.em_troca() && hora::agora(d))
                nav.ir(telas::Tela::Relogio, agora);
            break;
        }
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
        mexeram_em = agora;
        if (comando_telas(cmd, agora)) continue;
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
        } else if (std::strncmp(cmd, "colecao", 7) == 0 && (cmd[7] == 0 || cmd[7] == ' ')) {
            placa::esperar_envio();  // gravar na flash para os dois núcleos por um instante
            constelacao::comando(cmd[7] ? cmd + 8 : "", *nascidos[atual]);
        } else if (std::strcmp(cmd, "nativo") == 0) {
            mostrar_nativo();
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
            virado_teste = !virado_teste;
            if (virado_teste) gesto(movimento::Gesto::Virou, agora);
        } else if (std::strcmp(cmd, "levantar") == 0) {
            gesto(movimento::Gesto::Levantou, agora);
        } else if (std::strcmp(cmd, "ociosa") == 0) {
            c.ociosa(agora);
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
    if (placa::so_conferindo()) {  // dormia nos 5%: sem carregador, volta a dormir sem acender nada
        const float v = placa::bateria_volts();
        const bool voltou = bateria::voltou(tensao_antes, v);
        ESP_LOGI(TAG, "Bateria: %.2f V (antes %.2f): %s", v, tensao_antes, voltou ? "carregando, acordei" : "continuo dormindo");
        tensao_antes = v;
        if (!voltou) placa::dormir(0);
    }
    placa::iniciar();

    const int w = placa::largura(), h = placa::altura();
    // O desenho fica na RAM interna (rápida): a faixa (~77 KB), a cena (lista de desenho do quadro)
    // e o animador. O quadro pronto vai para um de dois quadros inteiros na PSRAM (115 KB cada):
    // a tela recebe o quadro inteiro de uma vez enquanto o próximo é desenhado no outro. Mandar
    // faixa por faixa, enquanto desenha, deixava a tela meio quadro novo, meio velho por ~25 ms
    // (o "rasgo" quando o rosto mexe rápido).
    // Primeiro o que não encolhe: o rádio e a cena, que precisa de um pedaço inteiro.
    esp_err_t e_nvs = nvs_flash_init();
    if (e_nvs == ESP_ERR_NVS_NO_FREE_PAGES || e_nvs == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        nvs_flash_erase();  // memória num formato velho: começa limpa
        e_nvs = nvs_flash_init();
    }
    if (e_nvs != ESP_OK) ESP_LOGW(TAG, "Memoria (nvs) nao iniciou: %s", esp_err_to_name(e_nvs));
    if (!radio::iniciar(PACOTE.n_arquetipos)) ESP_LOGW(TAG, "Sem o radio: o resto funciona igual");
    if (uint8_t mac[6]; esp_efuse_mac_get_default(mac) == ESP_OK) brinca.iniciar(contratos::id_aparelho(mac), esp_random());
    void* cena_mem = heap_caps_malloc(sizeof(nebulosa::Cena), MALLOC_CAP_INTERNAL);
    anim_mem = heap_caps_malloc(sizeof(nebulosa::Animador), MALLOC_CAP_INTERNAL);
    comp_mem = heap_caps_malloc(sizeof(Comportamento), MALLOC_CAP_INTERNAL);
    // Duas memórias de faixa (uma por núcleo), do maior tamanho que ainda deixe SOBRA para as tarefas, os
    // sensores e o rádio ligado.
    constexpr size_t SOBRA = 48 * 1024;
    void* memoria = nullptr;
    for (int f : {40, 24, 20, 16, 12, 8}) {
        const size_t b = desenho::Quadro::bytes_necessarios(w, f);
        memoria = heap_caps_malloc(b, MALLOC_CAP_INTERNAL);
        memoria_ajudante = heap_caps_malloc(b, MALLOC_CAP_INTERNAL);
        if (memoria && memoria_ajudante && heap_caps_get_free_size(MALLOC_CAP_INTERNAL) >= SOBRA) {
            FAIXA = f;
            break;
        }
        heap_caps_free(memoria);
        heap_caps_free(memoria_ajudante);
        memoria = memoria_ajudante = nullptr;
    }
    ESP_LOGI(TAG, "Tela %d x %d, faixas de %d linhas, desenho nos 2 nucleos", w, h, FAIXA);
    comecar_ajudante = xSemaphoreCreateBinary();
    ajudante_pronto = xSemaphoreCreateBinary();
    xTaskCreatePinnedToCore(tarefa_ajudante, "desenho", 8192, nullptr, 3, nullptr, 1);
    uint16_t* envio[2];
    for (auto& e : envio)
        e = static_cast<uint16_t*>(
            heap_caps_aligned_alloc(64, w * h * sizeof(uint16_t), MALLOC_CAP_SPIRAM | MALLOC_CAP_DMA));
    // os dois lugares do bichinho (~30 KB cada), na PSRAM: a RAM interna é do rádio e do desenho
    for (auto& n : nascidos)
        n = static_cast<nebulosa::Nascido*>(heap_caps_malloc(sizeof(nebulosa::Nascido), MALLOC_CAP_SPIRAM));
    if (!memoria || !envio[0] || !envio[1] || !cena_mem || !anim_mem || !comp_mem || !nascidos[0] || !nascidos[1]) {
        ESP_LOGE(TAG, "Sem memoria para o desenho");
        return;
    }
    auto* cena = new (cena_mem) nebulosa::Cena();
    // Cantos pretos, calculados uma vez. No vidro redondo não são pintados: num swipe eles
    // apareceriam como um retângulo preto em volta da tela que desliza.
    const desenho::Cantos* cantos = placa::VIDRO_REDONDO ? nullptr : new desenho::Cantos(w, h);
    audio::iniciar(ouviu);
    tem_movimento = sensores::iniciar(sentiu);
    if (!tem_movimento) ESP_LOGW(TAG, "Sem o sensor de movimento: o resto funciona igual");
    const int64_t t_nascer = esp_timer_get_time();
    char codigo_salvo[24];
    int arq_salvo = 0, ed_salvo = 0;
    bool lembrou = false;
    if (TESTE_NASCER_NO_BOOT) {
        lembrou = e_nvs == ESP_OK && lembrar_bichinho(codigo_salvo, arq_salvo, ed_salvo) &&
                  nascer(codigo_salvo, arq_salvo, ed_salvo);
        if (lembrou) ESP_LOGI(TAG, "Voltou o ultimo bichinho guardado");
    }
    if (!lembrou && !nascer(CODIGO_PADRAO, nebulosa::achar_arquetipo(PACOTE, ARQUETIPO_PADRAO), EDICAO_PADRAO)) return;
    ESP_LOGI(TAG, "Sorteio feito em %.1f ms; RAM interna livre: %u KB", (esp_timer_get_time() - t_nascer) / 1000.f,
             unsigned(heap_caps_get_free_size(MALLOC_CAP_INTERNAL) / 1024));
    lembrar_ajustes();
    aplicar_ajustes();
    hora::iniciar();
    caminhada::iniciar();
    placa::ao_desligar([] { hora::gravar(), caminhada::guardar(); });
    constelacao::iniciar();
    lembrar_festas();
    ESP_LOGI(TAG, "RAM interna livre com a colecao: %u KB", unsigned(heap_caps_get_free_size(MALLOC_CAP_INTERNAL) / 1024));
    iniciar_telas();
    ajuda();
    engolir_toque = placa::acordou_do_sono();  // o toque que acordou não cutuca
    if (!engolir_toque) tocar(sons::Som::Jingle);  // v1: "tô pronto!"

    int quadros = 0, quadro_envio = 0;
    int64_t t_animar = 0, t_desenho = 0, t_espera = 0, t_cantos = 0, t_conversao = 0;
    const int64_t inicio = esp_timer_get_time();
    int64_t ultimo = inicio, ultimo_aviso = ultimo;
    bool avisou_estouro = false;
    // Feature de teste: segurar o BOOT por SEGURAR_NASCER s = bichinho novo (ver TESTE_NASCER_NO_BOOT).
    double boot_desde = -1;   // quando o BOOT foi apertado (-1 = solto)
    bool boot_preso = false;  // já fez nascer neste aperto: espera soltar
    // Desenha nos dois núcleos.
    const auto desenhar = [&](const desenho::Lista& lista, desenho::Cor fundo, uint16_t* destino,
                              const telas::Pintor* rostinhos = nullptr, int lado = 0) {  // lado = desenha menor, para a bolha
        trabalho = {&lista, lado ? nullptr : cantos, fundo, destino, lado ? lado : w, lado ? lado : h, nullptr, 0, rostinhos};
        proxima_faixa = 0;
        xSemaphoreGive(comecar_ajudante);
        const int64_t t = esp_timer_get_time();
        desenhar_faixas(trabalho, memoria);
        const int64_t tm = esp_timer_get_time();
        xSemaphoreTake(ajudante_pronto, portMAX_DELAY);
        t_cantos += tm - t;                        // o tempo do núcleo 0 sozinho
        t_conversao += esp_timer_get_time() - tm;  // quanto esperou o núcleo 1
    };
    int minuto_na_tela = -1;  // o que o relógio está mostrando
    // Desenha um lugar inteiro da navegação (o rosto, como está na cena).
    const auto desenhar_lugar = [&](const telas::Lugar& l, uint16_t* destino) {
        if (l.tela == telas::Tela::Constelacao) {
            const telas::Celula meio = telas::celula(l.foco);
            const auto cam = l == nav.lugar() ? nav.camera(audio::agora())
                                              : telas::Navegador::Camera{float(meio.q), float(meio.r)};
            const telas::Papel& p = l.card >= 0 ? pintor->card(colecao_na_tela(), l.card, data_do_card(l.card))
                                                : pintor->constelacao(colecao_na_tela(), l.foco, cam);
            desenhar(p.lista(), p.fundo(), destino, pintor);
        } else if (l.tela == telas::Tela::Astrolabio) {
            const colecao::Colecao* c = constelacao::minha_colecao();
            const telas::Papel& p = pintor->astrolabio(caminhada::total(), l.signo,
                                                       l == nav.lugar() ? nav.roda(audio::agora()) : float(l.foco), c ? c->em(constelacao::vaga_de(*nascidos[atual])) : nullptr);
            desenhar(p.lista(), p.fundo(), destino, pintor);
        } else if (l.tela == telas::Tela::Cristais) {
            const double t = audio::agora();
            const telas::Papel& p = pintor->cristais(caminhada::cristais(), caminhada::total(), t,
                                                     abrindo_em >= 0 ? float(t - abrindo_em) : -1.f);
            desenhar(p.lista(), p.fundo(), destino);
        } else if (l.tela == telas::Tela::Eu) {
            const colecao::Colecao* c = constelacao::minha_colecao();
            const contratos::Registro* r = c ? c->em(constelacao::vaga_de(*nascidos[atual])) : nullptr;
            char versao[48];
            std::snprintf(versao, sizeof(versao), "%s%s", esp_app_get_description()->version,
                          placa::shield().algum() ? " + shield" : "");
            telas::Sobre sobre;
            sobre.versao = versao;
            sobre.silencioso = silencioso, sobre.volume = volume, sobre.toque = firmeza, sobre.encontros = encontros_ligados;
            if (r) {
                sobre.dias = hora::dias_desde(r->data);
                const int64_t vida = hora::idade(r->data, hora::utc());
                if (vida >= 0) sobre.dias_vida = int(vida / 86400);
            }
            const telas::Papel& p = pintor->eu(*nascidos[atual], r, telas::Parte(l.parte), sobre);
            desenhar(p.lista(), p.fundo(), destino);
        } else if (l.tela == telas::Tela::Relogio) {
            tm d;
            const bool sabe = hora::agora(d);
            minuto_na_tela = sabe ? d.tm_min : -1;
            const telas::Papel& p = pintor->relogio(nascidos[atual]->b.fundo, sabe ? &d : nullptr);
            desenhar(p.lista(), p.fundo(), destino);
        } else {
            const colecao::Colecao* c = constelacao::minha_colecao();
            const contratos::Registro* r = l.rosto >= 0 && c ? c->em(l.rosto) : nullptr;
            const nebulosa::Cena* outra = r ? pintor->rosto_de(*r) : nullptr;
            if (!outra) anim->montar(*cena);
            const nebulosa::Cena& x = outra ? *outra : *cena;
            desenhar(x.lista(), x.fundo, destino);
        }
    };
    const auto enviar = [&] {
        if (de_ponta) std::reverse(envio[quadro_envio], envio[quadro_envio] + w * h);  // meia volta exata
        placa::enviar_faixa(0, h, envio[quadro_envio]);  // o quadro inteiro (espera o anterior terminar)
        quadro_envio ^= 1;
    };
    // Gira o que está na tela por meia volta, passa um pouco e volta, como uma mola.
    const auto meia_volta = [&] {
        constexpr double DURA = .5;
        std::memcpy(foto[0], envio[quadro_envio ^ 1], size_t(w) * h * 2);
        const double ini = audio::agora();
        int n = 0;
        for (double k = 0; k < 1; n++) {
            k = std::fmin(1., (audio::agora() - ini) / DURA);
            const float f = float(k) - 1, passa = 1.5f;
            trabalho = {};
            trabalho.destino = envio[quadro_envio];
            trabalho.w = w, trabalho.h = h;
            trabalho.girar = foto[0];
            trabalho.angulo = 3.14159265f * (1 + (passa + 1) * f * f * f + passa * f * f);
            proxima_faixa = 0;
            xSemaphoreGive(comecar_ajudante);
            desenhar_faixas(trabalho, memoria);
            xSemaphoreTake(ajudante_pronto, portMAX_DELAY);
            placa::enviar_faixa(0, h, envio[quadro_envio]);
            quadro_envio ^= 1;
            vTaskDelay(1);
        }
        ESP_LOGI(TAG, "Meia volta: %d quadros (%.0f por segundo)", n, n / (audio::agora() - ini));
    };
    double virou_em = -1;
    bool apagada = false;
    bool deslizando = false;       // as fotos são deste swipe
    bool parada = false;           // Constelação e Eu são imagens paradas: só redesenha se algo mudou
    int64_t prox_antecipar = 0;    // no rosto, faz um rostinho da Constelação de vez em quando
    int sw_quadros = 0, cam_quadros = 0;
    int64_t cam_inicio = 0;
    int64_t sw_inicio = 0, sw_foto = 0;
    while (true) {
        const int64_t t0 = esp_timer_get_time();
        const double agora = audio::agora();  // o mesmo relógio dos ouvidos
        const bool boot = placa::botao_boot();
        if (!boot) boot_desde = -1;
        else if (boot_desde < 0) boot_desde = agora;
        if (TESTE_NASCER_NO_BOOT && boot && !boot_preso && agora - boot_desde >= SEGURAR_NASCER) {
            char codigo[16];
            sortear_codigo(codigo);
            const nebulosa::Nascido& velho = *nascidos[atual];
            if (nascer(codigo, velho.arquetipo, velho.edicao)) {
                ESP_LOGI(TAG, "Nasceu um bichinho novo! (para voltar ao padrao: nascer padrao)");
                entrar_na_constelacao();
                comp->evento(Evento::Chamado, agora);  // olha para você: "oi!"
                nav.ir(telas::Tela::Rosto, agora);  // se ele estava em outra tela
                tocar(sons::Som::Jingle);
            }
            boot_preso = true;
        }
        if (!boot) boot_preso = false;
        ler_comandos(agora);
        hora::passo();
        static double prox_bateria = 0;
        if (agora >= prox_bateria) {
            prox_bateria = agora + 5;
            carga.leu(placa::bateria_volts(), placa::no_computador(), agora);
        }
        {
            const bool fingindo = bateria_teste >= 0, energia = !fingindo && carga.carregando();
            static int antes = -1;  // ao ligar já na energia, não come
            if (antes == 0 && energia) comp->evento(Evento::Plugou, agora);
            antes = energia;
            const bool fome = fingindo ? bateria_teste < bateria::FOME : carga.com_fome();
            if (fome != comp->com_fome()) comp->fome(fome);  // um rosto novo também fica sabendo
        }
        if (carga.critica(agora) || (bateria_teste >= 0 && bateria_teste <= bateria::CRITICA)) {
            ESP_LOGW(TAG, "Bateria no fim: dormindo");
            adormecer(0);
        }
        cuidar_dos_encontros(agora);
        if (caminhada::passo(agora) && (nav.lugar().tela == telas::Tela::Astrolabio || nav.lugar().tela == telas::Tela::Cristais)) redesenhar = true;
        // A imagem passeia até 5 pontos em volta do lugar, 1 por vez: nenhuma borda fica parada no vidro.
        placa::deslocar(int(std::lround(5 * std::sin(agora * 6.2832 / 83))), int(std::lround(5 * std::sin(agora * 6.2832 / 59))));
        if (pedir_fundo && !nav.em_troca()) {
            // O que foi mandado para a tela: onde há algo diferente do fundo, dentro do vidro?
            pedir_fundo = false;
            const uint16_t* q = envio[quadro_envio ^ 1];
            const uint16_t cor = q[(h - 12) * w + w / 2];
            int n = 0, x0 = w, x1 = -1, y0 = h, y1 = -1;
            for (int y = 0; y < h; y++)
                for (int x = 0; x < w; x++) {
                    const int cx = 2 * x - w + 1, cy = 2 * y - h + 1;
                    if (cx * cx + cy * cy > (w - 4) * (w - 4) || q[y * w + x] == cor) continue;
                    n++, x0 = std::min(x0, x), x1 = std::max(x1, x), y0 = std::min(y0, y), y1 = std::max(y1, y);
                }
            ESP_LOGI(TAG, "Fundo: tela %s, cor 0x%04X, %d pontos diferentes, x %d a %d, y %d a %d",
                     telas::nome(nav.lugar().tela), unsigned(__builtin_bswap16(cor)), n, x0, x1, y0, y1);
            for (int y = y0; y <= y1; y += 8) {  // um desenho de letrinhas do que foi mandado
                char l[64];
                int k = 0;
                for (int x = 0; x < w && k < 63; x += 7) l[k++] = q[y * w + x] == cor ? '.' : '#';
                l[k] = 0;
                ESP_LOGI(TAG, "%s", l);
            }
        }
        // Tela contra a mesa: apaga, e nada dispara até desvirar.
        const bool mesa = mesa_teste || (tem_movimento && sensores::tela_para_baixo());
        static bool mesa_antes = false;
        if (boot || (mesa_antes && !mesa)) mexeram_em = agora;  // desvirar da mesa também acende
        mesa_antes = mesa;
        if (!apagada && (comp->dancando(agora) || (tem_movimento && sensores::agitacao() > MEXEU_G))) mexeram_em = agora;
        if (int x, y; apagada && !mesa && placa::toque(x, y)) mexeram_em = agora, leve_ate = -1, engolir_toque = true;
        const bool cochilo = (agora < leve_ate || agora - mexeram_em > cochila_s) && !nav.em_troca();
        if (const bool apagar = mesa || cochilo; apagar != apagada) {
            apagada = apagar;
            tela_acesa = !apagada;
            if (apagada) {  // o vidro descansa no preto: com a luz apagada, a imagem ainda marcaria
                placa::luz(false);
                placa::esperar_envio();
                if (foto[0]) {
                    std::memset(foto[0], 0, size_t(w) * h * 2);
                    placa::enviar_quadro(foto[0]);
                }
            } else {
                ultimo = t0;
                parada = false;
                placa::luz(true);
            }
            ESP_LOGI(TAG, "Tela %s", !apagada ? "acesa" : mesa ? "apagada (virada para a mesa)" : "apagada (cochilo)");
        }
        if (apagada) {
            const bool leve = agora < leve_ate;
            if ((leve || (agora - mexeram_em > cochila_s + DORME_S && !placa::no_computador())) && !audio::tocando()) {
                ronda.comecar(agora, sorte());
                radio_dorme = !pode_encontrar() || !ronda.escutando(agora);
            } else {
                ronda.parar();
                radio_dorme = false;
            }
            if (radio_dorme) {
                // Contra a mesa o toque não vale: abre o olho de segundo em segundo para ver se desviraram.
                radio::ligar(false);
                const double ate = std::min(leve ? leve_ate - agora : 60., pode_encontrar() ? ronda.falta(agora) : 60.);
                const bool acordaram = placa::cochilar(mesa ? 1 : std::max(1, int(std::ceil(ate))), !mesa);
                if (!acordaram) dar_oi(audio::agora());
                hora::conferir();
                if (acordaram) engolir_toque = true;
                if (acordaram || (leve && audio::agora() >= leve_ate)) mexeram_em = audio::agora(), leve_ate = -1;
                if (acordaram) prox_bateria = audio::agora() + 5;
                if (mesa) vTaskDelay(pdMS_TO_TICKS(150));
            }
            if (leve) prox_bateria = audio::agora() + 5;  // o USB leva um instante para voltar: não é alguém ligando o cabo
            for (audio::Ouvido o; audio::proximo(o);) {
            }
            for (movimento::Gesto g; sensores::proximo(g);) {
            }
            vTaskDelay(pdMS_TO_TICKS(50));
            continue;
        }
        ronda.parar();
        radio_dorme = false;
        for (audio::Ouvido o; audio::proximo(o);) {
            if (brinca.na_tela()) continue;  // a música é da brincadeira
            if (o.tipo == ouvidos::Ouviu::Susto)
                comp->evento(Evento::Barulho, agora);
            else if (o.tipo == ouvidos::Ouviu::Musica)
                comp->musica(o.bpm, o.batida, agora);
        }
        for (movimento::Gesto g; sensores::proximo(g);) gesto(g, agora);
        if (tem_movimento) {
            float ox, oy;
            sensores::olhar(ox, oy);
            if (de_ponta) ox = -ox, oy = -oy;
            comp->olhos_movimento(ox, oy);
        }
        // De cabeça para baixo: 1 s confuso e o rosto gira até ficar de pé. Ao desvirar, volta na hora.
        const bool virado = virado_teste || (tem_movimento && sensores::virado());
        if (!virado) virou_em = -1;
        else if (virou_em < 0) virou_em = agora;
        if (const bool quer = virado && agora - virou_em >= 1; quer != de_ponta && !nav.em_troca() && pintor) {
            meia_volta();
            de_ponta = quer;
            parada = false;
            ultimo = esp_timer_get_time();
            continue;
        }
        const telas::Lugar pedido = nav.destino();
        const auto fim = nav.passo(agora);
        if (fim != telas::Navegador::Fim::Nada) parada = false;
        if (fim == telas::Navegador::Fim::Chegou && pedido.rosto >= 0) usar_rosto(pedido.rosto, agora);
        const bool carinho = dedo(agora);
        comp->entradas(carinho && !brinca.na_tela(), agora);
        contar_novidade(mexeram_em == agora || (tem_movimento && sensores::agitacao() > MEXEU_G), agora);
        if (nav.em_troca()) {
            // O swipe: o rosto congela na foto e as duas fotos deslizam coladas, na direção do dedo.
            if (!deslizando) {
                deslizando = true;
                std::memcpy(foto[0], envio[quadro_envio ^ 1], size_t(w) * h * 2);  // o que está na tela
                if (de_ponta) std::reverse(foto[0], foto[0] + w * h);
                if (nav.tem_destino()) desenhar_lugar(nav.destino(), foto[1]);
                sw_quadros = 0;
                sw_inicio = esp_timer_get_time();
                sw_foto = sw_inicio - t0;
            }
            telas::deslizar(envio[quadro_envio], foto[0], nav.tem_destino() ? foto[1] : nullptr, w, nav.dir(),
                            nav.avanco(audio::agora()), nav.por_cima());
            enviar();
            sw_quadros++;
            ultimo = esp_timer_get_time();  // o rosto continua de onde parou
            vTaskDelay(1);
            continue;
        }
        if (deslizando) {
            deslizando = false;
            const int64_t d = esp_timer_get_time() - sw_inicio;
            ESP_LOGI(TAG, "Swipe: fotos em %.0f ms, %d quadros em %.0f ms (%.0f por segundo)", sw_foto / 1000.f, sw_quadros,
                     d / 1000.f, sw_quadros * 1e6f / d);
            quadros = 0;
            t_animar = t_desenho = t_espera = t_cantos = t_conversao = 0;
            ultimo_aviso = esp_timer_get_time();
        }
        if (tm d; hora::agora(d)) comp->noite(d.tm_hour >= 21 || d.tm_hour < 6);
        static bool brincava = false;
        bool brincando = brinca.na_tela() && nav.lugar().tela == telas::Tela::Rosto;
        if (brincando && !brincava) {
            placa::esperar_envio();
            brincando = preparar_amigo();
        }
        encontros::Instante cena_dupla = {};
        if (brincando) {
            const double t = brinca.tempo(agora), saindo = brinca.saindo_ha(agora);
            cena_dupla = encontros::instante(brinca.jogo(), t, brinca.conduz(), saindo);
            static bool tocou = false;  // um alto-falante só: o de quem conduz
            if (!brincava) tocou = false;
            if (!tocou && t >= 1 && saindo < 0 && brinca.conduz()) {
                tocou = true;
                tocar(brinca.jogo() == encontros::Jogo::Danca ? sons::Som::Danca : sons::Som::Carinho);
            }
            atuar(*anim, cena_dupla.eu, t);
            atuar(*amigo.anim, cena_dupla.amigo, t);
        } else {
            comp->passo(agora);
        }
        if (brincava && !brincando && amigo.anim) amigo.anim->~Animador(), amigo.anim = nullptr;
        brincava = brincando;
        if (nav.lugar().tela == telas::Tela::Rosto) {  // nas outras telas ele espera parado
            forcas_da_fisica(agora, std::fmin(.05f, float(t0 - ultimo) / 1e6f));
            {
                // A física dos olhos foi afinada para ~30 quadros por segundo; com quadros lentos (14 na
                // ws146c) a mola da pupila fica instável e ela some. Então anda em passos de até 1/60 s.
                const float dt = float(t0 - ultimo) / 1e6f;
                const int passos = std::max(1, int(std::ceil(dt * 60)));
                for (int i = 0; i < passos; i++) anim->passo(dt / passos);
                for (int i = 0; brincando && i < passos; i++) amigo.anim->passo(dt / passos);
            }
            anim->montar(*cena);
            if (brincando) amigo.anim->montar(*amigo.cena);
        }
        ultimo = t0;
        if (cena->estourou() && !avisou_estouro) {
            ESP_LOGW(TAG, "A cena estourou (pontos ou formas demais): o rosto pode sair incompleto");
            avisou_estouro = true;
        }
        const telas::Lugar& onde = nav.lugar();
        if (onde.tela != telas::Tela::Rosto) {
            tm d;
            if (onde.tela == telas::Tela::Relogio && (hora::agora(d) ? d.tm_min : -1) != minuto_na_tela) parada = false;
            if (redesenhar) parada = redesenhar = false;
            const bool andando = nav.camera_andando(agora) || nav.roda_andando(agora);
            if (abrindo_em >= 0) {
                nav.mexeu(agora);
                const float f = float(agora - abrindo_em);
                if (!ja_nasceu && f >= telas::BRANCO_S) {
                    const double antes = audio::agora();
                    despertar(agora);
                    abrindo_em += audio::agora() - antes;  // o trabalho foi feito no branco: a conta não anda
                }
                static int quadros_dele = 0;
                quadros_dele++;
                if (f >= telas::DESPERTAR_S) {
                    ESP_LOGI(TAG, "Despertar: %.0f quadros por segundo", quadros_dele / telas::DESPERTAR_S);
                    quadros_dele = 0;
                    abrindo_em = -1;
                }
                parada = false;
            }
            const int no_centro = onde.tela == telas::Tela::Cristais ? caminhada::cristais().centro(caminhada::total()) : -1;
            if (no_centro >= 0 && caminhada::cristais().cheio(no_centro)) parada = false;  // o cheio flutua
            if (andando && !cam_quadros) cam_inicio = t0;
            if (andando || cam_quadros) parada = false;  // e mais um quadro, quando ela chega
            if (andando) {
                cam_quadros++;
            } else if (cam_quadros) {
                ESP_LOGI(TAG, "Camera: %d quadros em %.0f ms (%.0f por segundo)", cam_quadros, (t0 - cam_inicio) / 1000.f,
                         cam_quadros * 1e6f / float(t0 - cam_inicio));
                cam_quadros = 0;
            }
            if (!parada) {
                desenhar_lugar(onde, envio[quadro_envio]);
                if (abrindo_em >= 0) telas::clarao(envio[quadro_envio], w, telas::forca_do_clarao(float(audio::agora() - abrindo_em)));
                enviar();
                parada = true;
                if (onde.tela == telas::Tela::Constelacao && onde.card < 0 && !andando)
                    pintor->antecipar(colecao_na_tela(), onde.foco, 2);
            }
            if (andando) {
                vTaskDelay(1);
                continue;
            }
            if (pintor->preparar_um() == telas::Pintor::Feito::AVista) parada = false;
            vTaskDelay(pdMS_TO_TICKS(10));
            continue;
        }
        parada = false;
        if (pintor && !brincando && t0 >= prox_antecipar) {
            // Deixa o começo da Constelação pronto, um rostinho por vez, para o swipe não esperar.
            pintor->antecipar(colecao_na_tela(), contexto().foco, 1);
            const bool fez = pintor->preparar_um() != telas::Pintor::Feito::Nada;
            prox_antecipar = t0 + (fez ? 400000 : 1000000);
        }
        static double prox_marco = 5;
        if (!brincando && agora >= prox_marco) {
            prox_marco = agora + 1;
            ver_marco(agora);
        }
        const int64_t t1 = esp_timer_get_time();
        const nebulosa::Cena& fundo = brincando && cena_dupla.amigo_no_fundo ? *amigo.cena : *cena;
        desenhar(fundo.lista(), fundo.fundo, envio[quadro_envio]);
        if (brincando) {
            const nebulosa::Cena& outro = cena_dupla.amigo_no_fundo ? *cena : *amigo.cena;
            const float k = w / 412.f;
            const int lado = std::min(w, int(cena_dupla.d * k)), x = int(cena_dupla.x * k), y = int(cena_dupla.y * k);
            if (x - lado / 2 < w && x + lado / 2 > 0) {
                // A bolha é redesenhada um quadro sim, outro não: na tela de 412, dois rostos por quadro pesam.
                static int lado_pronto = 0;
                static bool pula = false;
                static const nebulosa::Cena* de_quem = nullptr;
                pula = !pula && lado == lado_pronto && de_quem == &outro;
                if (!pula) desenhar(outro.lista(), outro.fundo, foto[1], nullptr, lado);
                lado_pronto = lado, de_quem = &outro;
                telas::bolha(envio[quadro_envio], w, foto[1], lado, x, y, 5 * k);
            }
        }
        // Andando, um aro fininho acompanha o cristal que está enchendo; parado, some.
        if (const double ate = std::max(caminhada::andou_em() + 5, aro_ate); agora < ate && !brincando) {
            const int i = caminhada::cristais().enchendo(caminhada::total());
            if (i >= 0) telas::aro(envio[quadro_envio], w, caminhada::cristais().fracao(i), telas::cor_da_essencia(jornada::cristal(i).tipo), float(std::min(1., ate - agora)));
        }
        if (festa_em >= 0) {
            telas::festa(envio[quadro_envio], w, float(agora - festa_em), festa_marco);
            if (agora - festa_em >= telas::FESTA_S) festa_em = -1;
        }
        const int64_t te = esp_timer_get_time();
        enviar();
        const int64_t espera = esp_timer_get_time() - te;
        const int64_t t2 = esp_timer_get_time();
        t_animar += t1 - t0;
        t_desenho += t2 - t1 - espera;
        t_espera += espera;
        quadros++;

        if (t2 - ultimo_aviso >= 1000000) {
            ESP_LOGI(TAG,
                     "%d quadros por segundo | por quadro: animar %.1f ms, desenhar %.1f ms (nucleo 0 %.1f, espera do nucleo 1 %.1f), "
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
