// As contas da hora, sem nada de placa: rodam igual no PC (testes/pc/teste_hora.cpp).
// Fonte: docs/origem/handoff-idade-1512.md.
#pragma once
#include <cstdint>

namespace hora {

constexpr uint32_t MINIMO = 1767225600;  // 01/01/2026: antes disso, ninguém acertou a hora
constexpr uint32_t GRAVA_HORA_S = 900;  // s entre gravações do último horário conhecido (faixa 900 a 3600)
constexpr uint32_t FOLGA_S = 120;        // ligado, o relógio do chip e o da placa não se afastam mais que isto

// Ao ligar. `lida` = relógio da placa (0 = não vale); `conhecida` = a última guardada (0 = nenhuma).
// Devolve a hora que vale, ou 0 se o toy não sabe. Nunca volta para trás.
inline uint32_t ao_ligar(uint32_t lida, uint32_t conhecida) {
    if (lida < MINIMO) lida = 0;
    if (conhecida < MINIMO) conhecida = 0;
    return lida > conhecida ? lida : conhecida;
}

// Já ligado: o relógio da placa é mais preciso, mas um salto nele é defeito, não tempo que passou.
inline uint32_t ja_ligado(uint32_t lida, uint32_t sistema) {
    const uint32_t longe = lida > sistema ? lida - sistema : sistema - lida;
    return longe <= FOLGA_S ? lida : sistema;
}

// Segundos de vida, contando o tempo desligado; -1 = não dá para saber.
inline int64_t idade(uint32_t nasceu, uint32_t agora) {
    return nasceu < MINIMO || agora < nasceu ? -1 : int64_t(agora) - nasceu;
}

}  // namespace hora
