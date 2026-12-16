// Encontros (docs/ux/toy.md): dois toys trocam um cartão estelar com o DNA do rosto ativo, e o outro
// entra na Constelação como carta cinza. Aqui fica a regra; o rádio é main/radio.cpp. C++ puro.
//
// O formato do cartão é PROVISÓRIO até chegar o contrato C5, e ainda não leva a assinatura da
// chave da família: qualquer aparelho que conheça o formato consegue mandar um.
#pragma once
#include <cstddef>
#include <cstdint>

#include "colecao.h"

namespace encontros {

struct Cartao {
    contratos::Tipo tipo = contratos::Tipo::Nativo;
    uint8_t linha = 0;
    uint8_t pacote = contratos::PACOTE_ED1;
    uint8_t arquetipo = 0;
    uint32_t dna = 0;
};

// O bit alto do tipo = "estou dormindo, me responda já".
// "AB*", versão 1, tipo, linha, pacote, arquétipo, DNA (little-endian). Quem mandou é o MAC do rádio.
inline constexpr size_t TAM_CARTAO = 12;
void escrever(const Cartao& c, uint8_t bytes[TAM_CARTAO], bool responda = false);
// false (e `c` intacto) se não for um cartão que este firmware saiba desenhar.
bool ler(const uint8_t* bytes, size_t n, int n_arquetipos, Cartao& c, bool* responda = nullptr);

// O laço sobe com os reencontros.
inline constexpr int AMIGO = 5, MELHOR_AMIGO = 20;
const char* laco(int reencontros);

// O último dia em que cada rosto foi visto, para contar um reencontro por dia. Vai inteiro para a flash.
struct Vistos {
    static constexpr int N = 64;
    struct {
        uint32_t origem, dna;
        int32_t dia;
    } lista[N];
    uint32_t prox;
    int achar(uint32_t origem, uint32_t dna) const;  // -1 = não está
    void anotar(uint32_t origem, uint32_t dna, int32_t dia);
};

// Vagas que os encontros nunca ocupam, para sempre caber um bichinho seu.
inline constexpr int RESERVA = 50;

// Anotado: só passou a saber o dia; não conta.
enum class Resultado : uint8_t { Nada, Novo, Reencontro, Cheia, Falhou, Anotado };

// Chegou o cartão do aparelho `origem`. `utc` 0 = o toy não sabe a hora; `fuso_s` em segundos.
// Se não for Nada, `vistos` mudou e precisa ser guardado.
Resultado encontrar(colecao::Colecao& c, Vistos& vistos, const Cartao& cartao, uint32_t origem, uint32_t utc, int fuso_s);

}  // namespace encontros
