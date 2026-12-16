// A jornada de passos (docs/ux/toy.md): 12 signos, cada um desenhado como a sua constelação. Cada
// estrela é uma fase, com uma meta de passos. Tudo sai de um número só, o total de passos: nada
// regride, e nada mais precisa ser gravado.
// A curva (de 10 passos na fase 1.1 a 10 mil na última) é uma PROPOSTA do firmware.
// C++ puro: roda igual na placa e no PC.
#pragma once
#include <cstdint>

namespace jornada {

inline constexpr int SIGNOS = 12, MAX_ESTRELAS = 10;

struct Estrela {
    uint8_t x, y;  // 0 a 100, y para baixo
    int8_t de;     // de qual estrela a trilha vem; -1 = a primeira
};
struct Signo {
    const char* nome;
    const char* simbolo;  // riscos, no formato das letras (telas/papel.cpp)
    int n;
    Estrela estrelas[MAX_ESTRELAS];
};
const Signo& signo(int i);

int fases();                  // de todos os signos
uint32_t meta(int fase);      // passos que esta fase pede (0 = a primeira de todas)
uint32_t passos_de_tudo();

// Onde a pessoa está.
struct Lugar {
    int signo = 0;     // SIGNOS = completou os 12
    int estrela = 0;   // a próxima a alcançar
    int fase = 0;      // contando desde a primeira de todas
    uint32_t andou = 0, meta = 0;  // nesta fase
    bool acabou() const { return signo >= SIGNOS; }
    float fracao() const { return meta ? float(andou) / float(meta) : 0.f; }
};
Lugar onde(uint32_t passos);
// Quantas estrelas do signo já foram alcançadas.
int alcancadas(const Lugar& l, int signo);

}  // namespace jornada
