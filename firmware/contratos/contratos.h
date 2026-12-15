// Contratos do Astral Boy que o firmware usa: C1 (códigos e sementes) e C7 (registro de 32 bytes).
// Os formatos estão em contracts/ na raiz do repositório, com os vetores que este código, o site
// e a bancada precisam reproduzir (testes/pc/teste_contratos.cpp). C++ puro.
#pragma once
#include <cstddef>
#include <cstdint>

namespace contratos {

inline constexpr uint8_t PACOTE_ED1 = 1;

// ---- C1: códigos e sementes ----

uint64_t fnv1a64(const uint8_t* dados, size_t n);
uint64_t fmix64(uint64_t h);      // finalizador do MurmurHash3
uint64_t misturar(const uint8_t* dados, size_t n);  // fmix64(fnv1a64(...))
uint32_t dobrar(uint64_t h);      // h ^ (h >> 32), 32 bits de baixo

// "AB-XXXX-XXXX-C"
void codigo_do_dna(uint32_t dna, char codigo[16]);

// O bichinho com que a placa nasce. `linha`: nebulosa::PETG ou RESINA. Congela com o G1.
uint64_t mistura_nativo(const uint8_t mac[6], uint8_t linha, uint8_t pacote, uint8_t tentativa);
uint32_t dna_nativo(const uint8_t mac[6], uint8_t linha, uint8_t pacote, uint8_t tentativa);
// Id curto do aparelho: o campo "origem" do registro.
uint32_t id_aparelho(const uint8_t mac[6]);
// PROPOSTA (v2.1): ainda não usar para bichinhos de verdade.
uint32_t dna_ovo(const uint8_t mac[6], uint8_t pacote, uint16_t numero, uint64_t aleatorio);

// ---- C7: registro do bichinho ----

inline constexpr size_t TAM_REGISTRO = 32;
inline constexpr uint8_t FORMATO_REGISTRO = 1;

enum class Tipo : uint8_t { Nativo, Ovo, Filho, Amigo };
enum Marca : uint8_t { MEU = 1, ATIVO = 2, SUBIU = 4, TROCA = 8 };

struct Registro {
    Tipo tipo = Tipo::Nativo;
    uint8_t flags = 0;  // Marca
    uint8_t linha = 0;
    uint8_t pacote = PACOTE_ED1;
    uint8_t arquetipo = 0;
    uint8_t extra = 0;
    uint8_t evento = 0;
    uint32_t dna = 0;
    uint32_t data = 0;  // segundos Unix UTC
    uint32_t pai_a = 0, pai_b = 0;
    uint32_t origem = 0;
    uint16_t contador = 0;
};

void escrever(const Registro& r, uint8_t bytes[TAM_REGISTRO]);
// false (e `r` intacto) se não for um registro do formato 1.
bool ler(const uint8_t bytes[TAM_REGISTRO], Registro& r);

}  // namespace contratos
