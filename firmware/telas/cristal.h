// O desenho do cristal de essência astral e os dois efeitos feitos direto no quadro pronto: o
// clarão de quando ele se abre e o aro fininho no rosto enquanto a pessoa anda.
// C++ puro: roda igual na placa e no PC.
#pragma once
#include "cristais.h"
#include "papel.h"

namespace telas {

desenho::Cor cor_da_essencia(jornada::Essencia t);
// Lapidado, cheio de luz até `fracao`. `simples`: menos formas, para os pequenos.
void cristal(Papel& p, float x, float y, float altura, desenho::Cor cor, float fracao, bool simples);

// Clareia o quadro RGB565 inteiro: 1 = branco.
void clarao(uint16_t* quadro, int w, float forca);
// Um arco na borda do vidro, do topo em sentido horário.
void aro(uint16_t* quadro, int w, float fracao, desenho::Cor cor, float alfa);

// O despertar, em segundos: treme, clareia e, no branco, vira o card do bichinho.
inline constexpr float BRANCO_S = 1.7f, DESPERTAR_S = 2.6f;
float forca_do_clarao(float t);

}  // namespace telas
