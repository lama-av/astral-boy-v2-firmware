// O rádio dos Encontros: ESP-NOW, só entre toys. Não entra em rede nenhuma nem usa a internet.
#pragma once
#include <cstdint>

#include "brincadeira.h"
#include "encontros.h"

namespace radio {

// Reserva a memória do rádio (chamar cedo: ela é da RAM interna). false = sem rádio; o resto funciona igual.
bool iniciar(int n_arquetipos);
void ligar(bool sim);  // desligado não gasta nada; precisa estar desligado antes do sono leve
bool ligado();
void mandar(const encontros::Cartao& c);  // para todos os toys por perto
void mandar(const encontros::Recado& r);

// Dormindo: liga, dá um "oi" que pede resposta, ouve por um instante e desliga. Devolve quantos ms levou.
float oi(const encontros::Cartao& c);
// O cartão que o rádio manda sozinho, na hora, a quem pede resposta.
void meu_cartao(const encontros::Cartao& c);

struct Chegou {
    bool e_recado;  // da brincadeira; senão, um cartão
    encontros::Cartao cartao;
    encontros::Recado recado;
    uint32_t origem;  // o id do aparelho (contrato C1), tirado do MAC
    int8_t sinal;     // dBm: mais perto de 0 = mais perto
};
bool proximo(Chegou& c);

struct Conta {
    unsigned mandou, falhou, ouviu, estranhos, ois, respostas;
};
Conta conta();

}  // namespace radio
