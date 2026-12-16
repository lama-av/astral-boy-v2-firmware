#include "caminhada.h"

#include <cstdio>
#include <cstring>

#include "esp_log.h"
#include "esp_random.h"
#include "jornada.h"
#include "nvs.h"
#include "placa.h"
#include "sensores.h"

namespace caminhada {

namespace {
const char* TAG = "jornada";
constexpr double OLHAR_S = 1, GUARDAR_S = 300;
uint32_t soma = 0, gravada = 0;  // o total, e o que está na flash
uint32_t lido = 0;               // a última leitura do contador, que começa do zero ao ligar
double prox = 0, guardou_em = 0, andou = -1e9;
jornada::Cristais pedras;
bool pedras_mudaram = false;

bool do_sensor = false;          // quem conta: o sensor (até com o chip dormindo) ou a tarefa do movimento

// Os cristais viram um TEXTO do NVS, e não um blob: o blob pode sumir numa queda de energia (constelacao.cpp).
using Guardado = jornada::Cristais::Guardado;
constexpr size_t TEXTO = 2 * sizeof(Guardado) + 1;

void ler_cristais(nvs_handle_t h) {
    static char t[TEXTO];
    size_t n = sizeof(t);
    Guardado g;
    if (nvs_get_str(h, "cristais", t, &n) != ESP_OK || n != TEXTO) return;
    auto* b = reinterpret_cast<uint8_t*>(&g);
    for (size_t i = 0; i < sizeof(g); i++) {
        unsigned v;
        if (std::sscanf(t + 2 * i, "%2x", &v) != 1) return;
        b[i] = uint8_t(v);
    }
    if (g.versao == 1) pedras.guardado() = g;
}

bool gravar_cristais(nvs_handle_t h) {
    static char t[TEXTO];
    const Guardado g = pedras.guardado();
    const auto* b = reinterpret_cast<const uint8_t*>(&g);
    for (size_t i = 0; i < sizeof(g); i++) std::snprintf(t + 2 * i, 3, "%02x", unsigned(b[i]));
    return nvs_set_str(h, "cristais", t) == ESP_OK;
}

void avancar(uint32_t novos) {
    pedras.andar(novos, soma);
    soma += novos;
    pedras_mudaram = true;
}
}  // namespace

const jornada::Cristais& cristais() { return pedras; }
double andou_em() { return andou; }

void escolher_cristal(int i) {
    pedras.escolher(i);
    pedras_mudaram = true;
}

void abriu_cristal(int i) {
    pedras.abriu(i);
    pedras_mudaram = true;
    guardar();
}

void iniciar() {
    uint32_t n;
    do_sensor = placa::ler_passos(n);
    nvs_handle_t h;
    if (nvs_open("jornada", NVS_READONLY, &h) == ESP_OK) {
        nvs_get_u32(h, "passos", &soma);
        ler_cristais(h);
        nvs_close(h);
    }
    gravada = soma;
    if (!pedras.guardado().segredo) {  // a primeira vez neste aparelho
        esp_fill_random(&pedras.guardado().segredo, sizeof(uint64_t));
        pedras_mudaram = true;
        guardar();
    }
    relatar();
}

uint32_t total() { return soma; }

void guardar() {
    if (soma == gravada && !pedras_mudaram) return;
    placa::esperar_envio();  // gravar na flash para os dois núcleos por um instante
    nvs_handle_t h;
    if (nvs_open("jornada", NVS_READWRITE, &h) != ESP_OK) return;
    if (nvs_set_u32(h, "passos", soma) == ESP_OK && gravar_cristais(h) && nvs_commit(h) == ESP_OK)
        gravada = soma, pedras_mudaram = false;
    else ESP_LOGW(TAG, "Nao guardou os passos");
    nvs_close(h);
}

bool passo(double agora) {
    if (agora < prox) return false;
    prox = agora + OLHAR_S;
    uint32_t n = 0;
    if (!placa::ler_passos(n)) {
        if (do_sensor) return false;  // só uma leitura que falhou
        n = sensores::passos();
    }
    if (n < lido) lido = n;
    const uint32_t novos = n - lido;
    lido = n;
    if (novos) {
        const int antes = jornada::onde(soma).fase;
        avancar(novos);
        andou = agora;
        const jornada::Lugar l = jornada::onde(soma);
        if (l.fase != antes) {
            ESP_LOGI(TAG, "Alcancou uma estrela: agora na fase %d.%d", l.signo + 1, l.estrela + 1);
            guardar();
            guardou_em = agora;
        }
    }
    if (agora - guardou_em >= GUARDAR_S) {
        guardou_em = agora;
        guardar();
    }
    return novos > 0;
}

void somar(int passos) {
    if (passos >= 0) {
        avancar(uint32_t(passos));
    } else {
        soma = uint32_t(-passos) > soma ? 0 : soma + passos;
        if (!soma) pedras.limpar(), pedras_mudaram = true;
    }
    guardar();
    relatar();
}

void relatar() {
    const jornada::Lugar l = jornada::onde(soma);
    uint32_t n = 0;
    placa::ler_passos(n);
    if (l.acabou()) ESP_LOGI(TAG, "%u passos: completou os 12 signos", unsigned(soma));
    else ESP_LOGI(TAG, "%u passos: signo %d, fase %d.%d, %u de %u", unsigned(soma), l.signo + 1, l.signo + 1, l.estrela + 1,
                  unsigned(l.andou), unsigned(l.meta));
    const int c = pedras.centro(soma), e = pedras.enchendo(soma);
    int q[jornada::NA_TELA];
    ESP_LOGI(TAG, "Cristais: %d na mao, %d esperando, no centro o %d (%d de %d)%s%d", pedras.lista(soma, q), pedras.esperando(soma),
             c + 1, c < 0 ? 0 : pedras.carga(c), c < 0 ? 0 : int(jornada::cristal(c).pede), " | enchendo o ", e + 1);
    ESP_LOGI(TAG, "Desde que ligou: o sensor contou %d%s; o programa, %u", int(n), do_sensor ? "" : " (nao conta)",
             unsigned(sensores::passos()));
}

}  // namespace caminhada
