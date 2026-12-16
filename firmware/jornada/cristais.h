// Os cristais de essência astral (antes, "ovos" da jornada; Raphael, 16/12/2026). Algumas estrelas
// dão um cristal. Ele se enche com os passos e, cheio, desperta um bichinho quando o dono toca.
// Quais já foram ganhos sai do total de passos; só a carga e os já abertos são guardados.
// PROPOSTA do firmware: quais estrelas dão cristal e quantos passos cada um pede.
// C++ puro: roda igual na placa e no PC.
#pragma once
#include <cstdint>

namespace jornada {

enum class Essencia : uint8_t { Comum, Rara, Lendaria };
struct Cristal {
    int fase = 0;       // a estrela que dá este cristal
    Essencia tipo = Essencia::Comum;
    uint16_t pede = 0;  // passos para encher
};

// Em cada signo: comum na primeira estrela, raro na do meio e lendário na última. No 12º, sem o lendário.
inline constexpr int CRISTAIS = 35, NA_TELA = 9;
const Cristal& cristal(int i);
int ganhos(uint32_t passos);  // quantos este total de passos já deu

class Cristais {
public:
    // Os que estão na mão, do mais velho ao mais novo: até NA_TELA. Os outros esperam a vez.
    int lista(uint32_t passos, int (&quais)[NA_TELA]) const;
    int esperando(uint32_t passos) const;
    int centro(uint32_t passos) const;    // o que a tela mostra; -1 = nenhum
    int enchendo(uint32_t passos) const;  // o do centro, ou, se ele está cheio, o primeiro que não está; -1 = nenhum
    int carga(int i) const { return g_.carga[i]; }
    bool cheio(int i) const { return g_.carga[i] >= cristal(i).pede; }
    float fracao(int i) const { return float(g_.carga[i]) / float(cristal(i).pede); }
    void escolher(int i) { g_.centro = uint8_t(i); }
    // A pessoa andou `novos` passos, tendo `antes` no total.
    void andar(uint32_t novos, uint32_t antes);
    void abriu(int i) { g_.abertos |= 1ULL << i; }
    void limpar();  // teste: recomeça, com o mesmo segredo

    // O que fica na flash.
    struct Guardado {
        uint64_t abertos = 0;
        uint64_t segredo = 0;  // sorteado uma vez: com o número do cristal, decide quem nasce
        uint16_t carga[CRISTAIS] = {};
        uint8_t centro = 0;
        uint8_t versao = 1;
    };
    Guardado& guardado() { return g_; }
    const Guardado& guardado() const { return g_; }

private:
    Guardado g_;
};

}  // namespace jornada
