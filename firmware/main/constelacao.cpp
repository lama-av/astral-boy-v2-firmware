#include "constelacao.h"
#include "hora.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>

#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_mac.h"
#include "esp_random.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "nvs.h"
#include "nvs_flash.h"

namespace constelacao {

namespace {

using colecao::Colecao;
using colecao::Leitura;
using colecao::Vaga;
using contratos::Registro;

const char* TAG = "constelacao";
constexpr const char* PARTICAO = "colecao";

// Cada registro é um TEXTO do NVS (os 32 bytes em hexadecimal), de propósito, e não um blob.
// O blob são duas gravações (dados e índice). Se a energia cai entre elas e a versão anterior está
// na mesma página, o NVS do ESP-IDF v6.1 apaga a versão BOA ao ligar (Page::mLoadEntryTable procura
// a repetida sem olhar a versão) e o registro some. O texto é um item só: não passa por isso.
class NaFlash : public colecao::Memoria {
public:
    bool abrir(const char* gaveta) { return nvs_open_from_partition(PARTICAO, gaveta, NVS_READWRITE, &h_) == ESP_OK; }
    Leitura ler(int vaga, uint8_t b[contratos::TAM_REGISTRO]) override {
        char hex[TAM_TEXTO];
        size_t n = sizeof(hex);
        esp_err_t e = nvs_get_str(h_, Chave(vaga).t, hex, &n);
        if (e == ESP_OK) return n == sizeof(hex) && de_hex(hex, b) ? Leitura::Boa : Leitura::Falhou;
        if (e != ESP_ERR_NVS_NOT_FOUND && e != ESP_ERR_NVS_TYPE_MISMATCH) return Leitura::Falhou;
        // Coleção gravada pela etapa 8.3 (blob): ainda lida; vira texto na próxima gravação.
        n = contratos::TAM_REGISTRO;
        e = nvs_get_blob(h_, Chave(vaga).t, b, &n);
        if (e == ESP_ERR_NVS_NOT_FOUND) return Leitura::Vazia;
        return e == ESP_OK && n == contratos::TAM_REGISTRO ? Leitura::Boa : Leitura::Falhou;
    }
    bool gravar(int vaga, const uint8_t b[contratos::TAM_REGISTRO]) override {
        char hex[TAM_TEXTO];
        for (int i = 0; i < contratos::TAM_REGISTRO; i++) std::snprintf(hex + 2 * i, 3, "%02x", unsigned(b[i]));
        return valeu(nvs_set_str(h_, Chave(vaga).t, hex));
    }
    int ler_ativo() override {
        int32_t v = -1;
        return nvs_get_i32(h_, "ativo", &v) == ESP_OK ? int(v) : -1;
    }
    bool gravar_ativo(int vaga) override { return valeu(nvs_set_i32(h_, "ativo", vaga)); }
    bool limpar() { return valeu(nvs_erase_all(h_)); }

private:
    static constexpr int TAM_TEXTO = 2 * contratos::TAM_REGISTRO + 1;
    static int digito(char c) { return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1; }
    static bool de_hex(const char* hex, uint8_t* b) {
        for (int i = 0; i < contratos::TAM_REGISTRO; i++) {
            const int alto = digito(hex[2 * i]), baixo = digito(hex[2 * i + 1]);
            if (alto < 0 || baixo < 0) return false;
            b[i] = uint8_t(alto << 4 | baixo);
        }
        return true;
    }
    struct Chave {
        char t[16];
        explicit Chave(int vaga) { std::snprintf(t, sizeof(t), "r%d", vaga); }
    };
    bool valeu(esp_err_t e) {
        if (e == ESP_OK) e = nvs_commit(h_);
        if (e != ESP_OK) ESP_LOGW(TAG, "Nao gravou: %s", esp_err_to_name(e));
        return e == ESP_OK;
    }
    nvs_handle_t h_ = 0;
};

NaFlash flash_real, flash_teste;
Colecao* minha = nullptr;
Colecao* teste = nullptr;

Colecao* nova(NaFlash& f, const char* gaveta, int max) {
    if (!f.abrir(gaveta)) return nullptr;
    auto* v = static_cast<Vaga*>(heap_caps_malloc(sizeof(Vaga) * size_t(max), MALLOC_CAP_SPIRAM));
    if (!v) return nullptr;
    for (int i = 0; i < max; i++) new (&v[i]) Vaga();
    auto* c = new Colecao(f, v, max);
    c->carregar();
    return c;
}

void resumo(const char* nome, const Colecao& c) {
    nvs_stats_t s = {};
    nvs_get_stats(PARTICAO, &s);
    ESP_LOGI(TAG, "%s: %d de %d bichinhos, ativo %d, ilegiveis %d | memoria %u de %u", nome, c.quantos(), c.capacidade(),
             c.ativo(), c.ilegiveis(), unsigned(s.used_entries), unsigned(s.total_entries));
}

// ---- Teste de queda: registros de mentira em que cada campo sai do DNA. Um registro misturado
// (metade velho, metade novo) não fecha a conta. ----
Registro de_teste(int vaga, uint32_t rodada) {
    Registro r;
    const uint32_t d = contratos::dobrar(contratos::fmix64((uint64_t(rodada) << 32) | uint32_t(vaga + 1)));
    const bool amigo = vaga % 5 == 4;  // alguns cinza e todos os arquétipos, para ver na tela
    r.tipo = amigo ? contratos::Tipo::Amigo : contratos::Tipo::Ovo;
    r.flags = amigo ? 0 : contratos::MEU;
    r.arquetipo = uint8_t(vaga % 7);
    r.dna = d;
    r.data = rodada;
    r.pai_a = ~d;
    r.pai_b = d ^ 0xA5A5A5A5u;
    r.origem = d * 2654435761u;
    r.contador = uint16_t(vaga);
    return r;
}

void conferir_teste() {
    teste->carregar();
    int certos = 0, errados = 0;
    uint32_t maior = 0;
    for (int i = 0; i < MAX_TESTE; i++) {
        const Registro* r = teste->em(i);
        if (!r) continue;
        const Registro e = de_teste(i, r->data);
        const bool ok = r->dna == e.dna && r->pai_a == e.pai_a && r->pai_b == e.pai_b && r->origem == e.origem &&
                        r->contador == e.contador;
        (ok ? certos : errados)++;
        if (r->data > maior) maior = r->data;
    }
    ESP_LOGI(TAG, "Conferir: %d inteiros, %d misturados, %d ilegiveis, maior rodada %lu", certos, errados,
             teste->ilegiveis(), (unsigned long)maior);
}

void encher_teste() {
    flash_teste.limpar();
    teste->carregar();
    const int64_t t = esp_timer_get_time();
    for (int i = 0; i < MAX_TESTE; i++) {
        if (teste->adicionar(de_teste(i, 1)) != i) break;
        vTaskDelay(1);
    }
    ESP_LOGI(TAG, "Teste: %d gravados em %lld ms", teste->quantos(), (esp_timer_get_time() - t) / 1000);
    resumo("Teste", *teste);
}

// Regrava sem parar, para a energia ser cortada no meio. A tela fica parada de propósito.
// Com poucas vagas o mesmo registro é regravado várias vezes seguidas, o caso mais perigoso.
void tortura(int vagas) {
    if (teste->quantos() != MAX_TESTE) {
        ESP_LOGW(TAG, "Primeiro: colecao teste");
        return;
    }
    ESP_LOGW(TAG, "Regravando sem parar. Corte a energia quando quiser; depois: colecao conferir");
    uint32_t rodada = 1;
    for (int i = 0; i < MAX_TESTE; i++)
        if (teste->em(i)->data > rodada) rodada = teste->em(i)->data;
    for (uint32_t n = 1;; n++) {
        const int vaga = int(esp_random() % uint32_t(vagas));
        if (!teste->mudar(vaga, de_teste(vaga, ++rodada))) return;
        if (n % 100) continue;  // quase sem pausa: a queda cai no meio de uma gravação
        ESP_LOGI(TAG, "Tortura: %lu gravacoes", (unsigned long)n);
        vTaskDelay(1);
    }
}

void listar() {
    for (int i = 0; i < MAX_REGISTROS; i++) {
        const Registro* r = minha->em(i);
        if (!r) continue;
        char codigo[16];
        contratos::codigo_do_dna(r->dna, codigo);
        ESP_LOGI(TAG, "%3d %s | %s | %s%s", i, codigo, nebulosa::nome_edicao(r->linha),
                 r->flags & contratos::MEU ? "seu" : "conhecido", r->flags & contratos::ATIVO ? " | ativo" : "");
    }
}

bool registro_novo(const nebulosa::Nascido& n, Registro& r) {
    char hex[9];
    uint8_t mac[6] = {};
    if (!nebulosa::ler_codigo(n.codigo, hex) || esp_efuse_mac_get_default(mac) != ESP_OK) return false;
    r.tipo = contratos::Tipo::Ovo;  // bichinho de teste: nasceu aqui, mas não é o nativo
    r.flags = contratos::MEU;
    r.linha = uint8_t(n.edicao);
    r.arquetipo = uint8_t(n.arquetipo);
    r.dna = uint32_t(std::strtoul(hex, nullptr, 16));
    r.origem = contratos::id_aparelho(mac);
    r.data = hora::utc();  // 0 = o toy não sabe a hora
    return true;
}

}  // namespace

int guardar(const nebulosa::Nascido& n) {
    Registro r;
    if (!minha || !registro_novo(n, r)) return -1;
    int vaga = minha->achar(r.dna, r.linha, r.origem);
    if (vaga >= 0) {
        ESP_LOGI(TAG, "%s ja esta na colecao (vaga %d)", n.codigo, vaga);
        return vaga;
    }
    vaga = minha->adicionar(r);
    if (vaga < 0) {
        ESP_LOGW(TAG, "Nao guardou %s (colecao cheia ou memoria com problema)", n.codigo);
        return -1;
    }
    if (minha->ativo() < 0) minha->ativar(vaga);
    ESP_LOGI(TAG, "Guardou %s na vaga %d", n.codigo, vaga);
    return vaga;
}

bool cartao_de(const nebulosa::Nascido& n, encontros::Cartao& c) {
    Registro r;
    if (!registro_novo(n, r)) return false;
    c.tipo = r.tipo, c.linha = r.linha, c.pacote = r.pacote, c.arquetipo = r.arquetipo, c.dna = r.dna;
    return true;
}

encontros::Resultado encontrar(const encontros::Cartao& c, uint32_t origem) {
    using encontros::Resultado;
    static encontros::Vistos vistos;
    static bool leu = false;
    if (!minha) return Resultado::Nada;
    nvs_handle_t h;
    if (!leu) {
        leu = true;
        vistos = {};
        size_t n = sizeof(vistos);
        if (nvs_open("encontros", NVS_READONLY, &h) == ESP_OK) {
            if (nvs_get_blob(h, "vistos", &vistos, &n) != ESP_OK || n != sizeof(vistos)) vistos = {};
            nvs_close(h);
        }
    }
    const Resultado r = encontros::encontrar(*minha, vistos, c, origem, hora::utc(), hora::fuso_s());
    if (r == Resultado::Nada) return r;
    if (nvs_open("encontros", NVS_READWRITE, &h) == ESP_OK) {
        if (nvs_set_blob(h, "vistos", &vistos, sizeof(vistos)) != ESP_OK || nvs_commit(h) != ESP_OK)
            ESP_LOGW(TAG, "Nao guardou a lista de vistos");
        nvs_close(h);
    }
    return r;
}

bool ativar(int vaga) { return minha && minha->ativar(vaga); }

const colecao::Colecao* minha_colecao() { return minha; }

const colecao::Colecao* colecao_de_teste() {
    if (!teste && minha) teste = nova(flash_teste, "teste", MAX_TESTE);
    return teste;
}

int vaga_de(const nebulosa::Nascido& n) {
    Registro r;
    if (!minha || !registro_novo(n, r)) return -1;
    return minha->achar(r.dna, r.linha, r.origem);
}

int proximo_meu(const nebulosa::Nascido& n) {
    if (!minha) return -1;
    const int esta = vaga_de(n), cap = minha->capacidade();
    for (int k = 1; k <= cap; k++) {
        const int i = (esta + k + cap) % cap;
        const Registro* r = minha->em(i);
        if (r && i != esta && (r->flags & contratos::MEU)) return i;
    }
    return -1;
}

bool iniciar() {
    const int64_t t = esp_timer_get_time();
    const esp_err_t e = nvs_flash_init_partition(PARTICAO);
    if (e != ESP_OK) {
        ESP_LOGW(TAG, "Sem a colecao: %s", esp_err_to_name(e));
        return false;
    }
    minha = nova(flash_real, "constelacao", MAX_REGISTROS);
    if (!minha) {
        ESP_LOGW(TAG, "Sem a colecao: nao abriu");
        return false;
    }
    ESP_LOGI(TAG, "Carregada em %lld ms", (esp_timer_get_time() - t) / 1000);
    resumo("Constelacao", *minha);
    return true;
}

void comando(const char* args, const nebulosa::Nascido& atual) {
    if (!minha) {
        ESP_LOGW(TAG, "Sem a colecao (ver o comeco do monitor)");
        return;
    }
    int n = 0;
    if (!*args) {
        resumo("Constelacao", *minha);
        ESP_LOGI(TAG, "colecao lista | guardar (o bichinho da tela) | ativar <n> | teste | conferir | tortura [vagas] | limpar (so o teste)");
        return;
    }
    if (std::strcmp(args, "lista") == 0) return listar();
    if (std::strcmp(args, "guardar") == 0) {
        guardar(atual);
        return;
    }
    if (std::sscanf(args, "ativar %d", &n) == 1) {
        if (minha->ativar(n)) ESP_LOGI(TAG, "Ativo: vaga %d (o rosto da tela ainda nao muda)", n);
        else ESP_LOGW(TAG, "A vaga %d nao pode ser ativa", n);
        return;
    }
    if (!colecao_de_teste()) {
        ESP_LOGW(TAG, "Nao abriu a gaveta de teste");
        return;
    }
    if (std::strcmp(args, "teste") == 0) return encher_teste();
    if (std::strcmp(args, "conferir") == 0) return conferir_teste();
    if (std::strcmp(args, "tortura") == 0) return tortura(MAX_TESTE);
    if (std::sscanf(args, "tortura %d", &n) == 1 && n >= 1 && n <= MAX_TESTE) return tortura(n);
    if (std::strcmp(args, "limpar") == 0) {
        flash_teste.limpar();
        teste->carregar();
        return resumo("Teste", *teste);
    }
    ESP_LOGW(TAG, "Nao conheco 'colecao %s'", args);
}

}  // namespace constelacao
