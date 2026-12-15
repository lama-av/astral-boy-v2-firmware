#include "contratos.h"

#include <cstdio>
#include <cstring>

#include "sorteio.h"

namespace contratos {

namespace {

constexpr uint8_t FLAGS_VALIDAS = MEU | ATIVO | SUBIU | TROCA;

// Byte a byte, sempre little-endian, sem depender do chip nem do arranjo da struct.
template <typename T>
void por(uint8_t* p, T v) {
    for (size_t i = 0; i < sizeof(T); i++) p[i] = uint8_t(v >> (8 * i));
}
template <typename T>
T pegar(const uint8_t* p) {
    T v = 0;
    for (size_t i = 0; i < sizeof(T); i++) v = T(v | (T(p[i]) << (8 * i)));
    return v;
}

}  // namespace

uint64_t fnv1a64(const uint8_t* dados, size_t n) {
    uint64_t h = 0xCBF29CE484222325ULL;
    for (size_t i = 0; i < n; i++) h = (h ^ dados[i]) * 0x100000001B3ULL;
    return h;
}

uint64_t fmix64(uint64_t h) {
    h ^= h >> 33;
    h *= 0xFF51AFD7ED558CCDULL;
    h ^= h >> 33;
    h *= 0xC4CEB9FE1A85EC53ULL;
    h ^= h >> 33;
    return h;
}

uint64_t misturar(const uint8_t* dados, size_t n) { return fmix64(fnv1a64(dados, n)); }

uint32_t dobrar(uint64_t h) { return uint32_t(h ^ (h >> 32)); }

void codigo_do_dna(uint32_t dna, char codigo[16]) {
    char hex[9];
    std::snprintf(hex, sizeof(hex), "%08lX", static_cast<unsigned long>(dna));
    std::snprintf(codigo, 16, "AB-%.4s-%.4s-%c", hex, hex + 4, nebulosa::verificador(hex));
}

uint64_t mistura_nativo(const uint8_t mac[6], uint8_t linha, uint8_t pacote, uint8_t tentativa) {
    uint8_t b[13] = {'A', 'B', '1', 'N'};
    std::memcpy(b + 4, mac, 6);
    b[10] = linha;
    b[11] = pacote;
    b[12] = tentativa;
    return misturar(b, sizeof(b));
}

uint32_t dna_nativo(const uint8_t mac[6], uint8_t linha, uint8_t pacote, uint8_t tentativa) {
    return dobrar(mistura_nativo(mac, linha, pacote, tentativa));
}

uint32_t id_aparelho(const uint8_t mac[6]) {
    uint8_t b[10] = {'A', 'B', '1', 'A'};
    std::memcpy(b + 4, mac, 6);
    return dobrar(misturar(b, sizeof(b)));
}

uint32_t dna_ovo(const uint8_t mac[6], uint8_t pacote, uint16_t numero, uint64_t aleatorio) {
    uint8_t b[21] = {'A', 'B', '1', 'O'};
    std::memcpy(b + 4, mac, 6);
    b[10] = pacote;
    por(b + 11, numero);
    por(b + 13, aleatorio);
    return dobrar(misturar(b, sizeof(b)));
}

void escrever(const Registro& r, uint8_t b[TAM_REGISTRO]) {
    b[0] = FORMATO_REGISTRO;
    b[1] = uint8_t(r.tipo);
    b[2] = r.flags & FLAGS_VALIDAS;
    b[3] = r.linha;
    b[4] = r.pacote;
    b[5] = r.arquetipo;
    b[6] = r.extra;
    b[7] = r.evento;
    por(b + 8, r.dna);
    por(b + 12, r.data);
    por(b + 16, r.pai_a);
    por(b + 20, r.pai_b);
    por(b + 24, r.origem);
    por(b + 28, r.contador);
    b[30] = b[31] = 0;
}

bool ler(const uint8_t b[TAM_REGISTRO], Registro& r) {
    if (b[0] != FORMATO_REGISTRO || b[1] > uint8_t(Tipo::Amigo) || (b[2] & ~FLAGS_VALIDAS) ||
        b[3] >= nebulosa::N_EDICOES || b[30] || b[31])
        return false;
    r.tipo = Tipo(b[1]);
    r.flags = b[2];
    r.linha = b[3];
    r.pacote = b[4];
    r.arquetipo = b[5];
    r.extra = b[6];
    r.evento = b[7];
    r.dna = pegar<uint32_t>(b + 8);
    r.data = pegar<uint32_t>(b + 12);
    r.pai_a = pegar<uint32_t>(b + 16);
    r.pai_b = pegar<uint32_t>(b + 20);
    r.origem = pegar<uint32_t>(b + 24);
    r.contador = pegar<uint16_t>(b + 28);
    return true;
}

}  // namespace contratos
