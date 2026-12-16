#include "encontros.h"

namespace encontros {

namespace {
constexpr uint8_t MARCA[4] = {'A', 'B', '*', 1};
constexpr uint8_t RESPONDA = 0x80;
constexpr int32_t SEM_DIA = -1;
int32_t dia_de(uint32_t utc, int fuso_s) { return utc ? int32_t((int64_t(utc) + fuso_s) / 86400) : SEM_DIA; }
}  // namespace

void escrever(const Cartao& c, uint8_t b[TAM_CARTAO], bool responda) {
    for (int i = 0; i < 4; i++) b[i] = MARCA[i], b[8 + i] = uint8_t(c.dna >> (8 * i));
    b[4] = uint8_t(uint8_t(c.tipo) | (responda ? RESPONDA : 0));
    b[5] = c.linha;
    b[6] = c.pacote;
    b[7] = c.arquetipo;
}

bool ler(const uint8_t* b, size_t n, int n_arquetipos, Cartao& c, bool* responda) {
    if (n != TAM_CARTAO) return false;
    for (int i = 0; i < 4; i++)
        if (b[i] != MARCA[i]) return false;
    const uint8_t tipo = b[4] & uint8_t(~RESPONDA);
    if (tipo > uint8_t(contratos::Tipo::Filho) || b[5] > 1 || b[6] != contratos::PACOTE_ED1 || b[7] >= n_arquetipos) return false;
    c.tipo = contratos::Tipo(tipo);
    if (responda) *responda = b[4] & RESPONDA;
    c.linha = b[5];
    c.pacote = b[6];
    c.arquetipo = b[7];
    c.dna = uint32_t(b[8]) | uint32_t(b[9]) << 8 | uint32_t(b[10]) << 16 | uint32_t(b[11]) << 24;
    return true;
}

const char* laco(int reencontros) {
    return reencontros >= MELHOR_AMIGO ? "Melhor amigo" : reencontros >= AMIGO ? "Amigo" : "Conhecido";
}

int Vistos::achar(uint32_t origem, uint32_t dna) const {
    for (int i = 0; i < N; i++)
        if (lista[i].origem == origem && lista[i].dna == dna && (origem || dna)) return i;
    return -1;
}

void Vistos::anotar(uint32_t origem, uint32_t dna, int32_t dia) {
    int i = achar(origem, dna);
    if (i < 0) i = int(prox++ % N);
    lista[i] = {origem, dna, dia};
}

Resultado encontrar(colecao::Colecao& c, Vistos& vistos, const Cartao& cartao, uint32_t origem, uint32_t utc, int fuso_s) {
    const int32_t hoje = dia_de(utc, fuso_s);
    const int visto = vistos.achar(origem, cartao.dna);
    const int vaga = c.achar(cartao.dna, cartao.linha, origem);
    if (vaga < 0) {
        if (visto >= 0 && vistos.lista[visto].dia >= hoje) return Resultado::Nada;  // já não coube hoje
        contratos::Registro r;
        r.tipo = cartao.tipo;
        r.linha = cartao.linha;
        r.pacote = cartao.pacote;
        r.arquetipo = cartao.arquetipo;
        r.dna = cartao.dna;
        r.data = utc;
        r.origem = origem;
        const bool cheia = c.quantos() + c.ilegiveis() + RESERVA >= c.capacidade();
        const bool entrou = !cheia && c.adicionar(r) >= 0;
        vistos.anotar(origem, cartao.dna, hoje);
        return cheia ? Resultado::Cheia : entrou ? Resultado::Novo : Resultado::Falhou;
    }
    contratos::Registro r = *c.em(vaga);
    if ((r.flags & contratos::MEU) || hoje == SEM_DIA) return Resultado::Nada;
    const int32_t antes = visto >= 0 ? vistos.lista[visto].dia : dia_de(r.data, fuso_s);
    if (hoje <= antes) return Resultado::Nada;
    vistos.anotar(origem, cartao.dna, hoje);
    if (antes == SEM_DIA) return Resultado::Anotado;  // o toy não sabia a hora: pode ter sido hoje mesmo
    if (r.contador < 0xFFFF) r.contador++;
    return c.mudar(vaga, r) ? Resultado::Reencontro : Resultado::Falhou;
}

}  // namespace encontros
