#include "jornada.h"

#include <cmath>

namespace jornada {

namespace {
// Constelações simplificadas: o suficiente para reconhecer, com uma trilha que dá para seguir.
const Signo TODOS[SIGNOS] = {
    {"Áries", "6cq6230q0104 6cq6290qc1c4", 4, {{8, 66, -1}, {58, 34, 0}, {82, 44, 1}, {92, 62, 2}}},
    {"Touro", "64qa4a8qac6cq2c28q2464 10q1464qb4b0", 7,
     {{10, 8, -1}, {46, 44, 0}, {58, 62, 1}, {38, 62, 2}, {4, 38, 3}, {76, 74, 2}, {96, 90, 5}}},
    {"Gêmeos", "10q62b0 1cq6abc 424a 828a", 8,
     {{16, 90, -1}, {26, 62, 0}, {32, 34, 1}, {38, 8, 2}, {66, 12, 3}, {68, 38, 4}, {74, 64, 5}, {88, 88, 6}}},
    {"Câncer", "32q5254q5636q1614q1232 14q1060qb0c2 96qb6b8qba9aq7a78q7696 b8qbc6cq1c0a", 5,
     {{12, 92, -1}, {46, 56, 0}, {52, 36, 1}, {58, 6, 2}, {90, 80, 1}}},
    {"Leão", "36q5658q5a3aq1a18q1636 57q1160qb0a4q988aq8ccb", 9,
     {{94, 32, -1}, {84, 14, 0}, {66, 18, 1}, {62, 38, 2}, {72, 52, 3}, {78, 74, 4}, {28, 66, 5}, {4, 78, 6}, {30, 44, 7}}},
    {"Virgem", "0122 2b22q5153 535b 53q8184 848aq8cbc 84qb3b6qb97c", 9,
     {{96, 26, -1}, {78, 36, 0}, {60, 44, 1}, {54, 26, 2}, {48, 4, 3}, {46, 62, 2}, {58, 92, 5}, {28, 54, 5}, {4, 62, 7}}},
    {"Libra", "0ccc 0949q2725q2161qa1a5qa789c9", 5, {{10, 90, -1}, {20, 46, 0}, {50, 8, 1}, {82, 42, 2}, {90, 88, 3}}},
    {"Escorpião", "0122 2b22q5153 535b 53q8184 848aq8cc9 99c9cc", 10,
     {{92, 6, -1}, {84, 26, 0}, {98, 46, 1}, {62, 34, 1}, {54, 50, 3}, {48, 72, 4}, {36, 90, 5}, {16, 92, 6}, {4, 74, 7}, {16, 58, 8}}},
    {"Sagitário", "0cc0 40c0c8 157b", 8,
     {{4, 64, -1}, {28, 54, 0}, {34, 84, 1}, {74, 82, 2}, {90, 60, 3}, {74, 44, 4}, {54, 50, 5}, {46, 16, 6}}},
    {"Capricórnio", "01q2123 232a 23q5154 545aq5c2c 59q5696qc6c9qcc9cq5c59", 8,
     {{4, 20, -1}, {14, 38, 0}, {36, 72, 1}, {52, 90, 2}, {78, 62, 3}, {96, 34, 4}, {70, 34, 5}, {42, 34, 6}}},
    {"Aquário", "05326592c5 0b386b98cb", 8,
     {{4, 42, -1}, {28, 28, 0}, {48, 18, 1}, {60, 30, 2}, {78, 16, 3}, {58, 54, 3}, {76, 72, 5}, {94, 94, 6}}},
    {"Peixes", "10q561c b0q76bc 16b6", 10,
     {{97, 56, -1}, {82, 46, 0}, {70, 58, 1}, {78, 74, 2}, {54, 80, 3}, {30, 86, 4}, {6, 94, 5}, {12, 64, 6}, {20, 36, 7}, {28, 8, 8}}},
};

constexpr double PRIMEIRA = 10, ULTIMA = 10000;

// De 10 a 10 mil, crescendo sempre na mesma proporção, em números redondos.
uint32_t calcular(int fase, int n) {
    const double v = PRIMEIRA * std::pow(ULTIMA / PRIMEIRA, double(fase) / (n - 1));
    const double redondo = v < 100 ? 5 : v < 300 ? 10 : v < 1000 ? 50 : v < 3000 ? 100 : 500;
    return uint32_t(std::floor(v / redondo + .5) * redondo);
}
}  // namespace

const Signo& signo(int i) { return TODOS[i < 0 || i >= SIGNOS ? 0 : i]; }

int fases() {
    int n = 0;
    for (const Signo& s : TODOS) n += s.n;
    return n;
}

uint32_t meta(int fase) {
    const int n = fases();
    return calcular(fase < 0 ? 0 : fase >= n ? n - 1 : fase, n);
}

uint32_t passos_de_tudo() {
    uint32_t t = 0;
    for (int i = 0, n = fases(); i < n; i++) t += meta(i);
    return t;
}

Lugar onde(uint32_t passos) {
    Lugar l;
    for (l.signo = 0; l.signo < SIGNOS; l.signo++)
        for (l.estrela = 0; l.estrela < TODOS[l.signo].n; l.estrela++, l.fase++) {
            l.meta = meta(l.fase);
            if (passos < l.meta) {
                l.andou = passos;
                return l;
            }
            passos -= l.meta;
        }
    l.estrela = 0, l.andou = l.meta = 0;
    return l;
}

int alcancadas(const Lugar& l, int s) { return s < l.signo ? signo(s).n : s == l.signo ? l.estrela : 0; }

}  // namespace jornada
