#include "cristais.h"

#include <cmath>

#include "jornada.h"

namespace jornada {

namespace {
struct Tabela {
    Cristal c[CRISTAIS];
    uint32_t com[CRISTAIS];  // o total de passos que dá cada um
    Tabela() {
        const int todas = fases();
        int k = 0, f = 0;
        uint32_t soma = 0;
        for (int s = 0; s < SIGNOS; s++) {
            const int n = signo(s).n;
            for (int e = 0; e < n; e++, f++) {
                soma += meta(f);
                const bool ultima = e == n - 1;
                if (!(e == 0 || e == n / 2 || (ultima && s < SIGNOS - 1))) continue;
                c[k].fase = f;
                c[k].tipo = e == 0 ? Essencia::Comum : ultima ? Essencia::Lendaria : Essencia::Rara;
                // O comum vai de 30 a 3 mil passos; o raro pede 3 vezes isso, e o lendário, 6.
                const double v = 30 * std::pow(100., double(f) / (todas - 1));
                const double redondo = v < 100 ? 5 : v < 1000 ? 10 : 100;
                const int vezes = c[k].tipo == Essencia::Comum ? 1 : c[k].tipo == Essencia::Rara ? 3 : 6;
                c[k].pede = uint16_t(std::floor(v / redondo + .5) * redondo * vezes);
                com[k++] = soma;
            }
        }
    }
};
const Tabela& tabela() {
    static const Tabela t;
    return t;
}
}  // namespace

const Cristal& cristal(int i) { return tabela().c[i < 0 || i >= CRISTAIS ? 0 : i]; }

int ganhos(uint32_t passos) {
    int n = 0;
    while (n < CRISTAIS && tabela().com[n] <= passos) n++;
    return n;
}

int Cristais::lista(uint32_t passos, int (&quais)[NA_TELA]) const {
    int n = 0;
    for (int i = 0, g = ganhos(passos); i < g && n < NA_TELA; i++)
        if (!(g_.abertos >> i & 1)) quais[n++] = i;
    return n;
}

int Cristais::esperando(uint32_t passos) const {
    int n = 0;
    for (int i = 0, g = ganhos(passos); i < g; i++) n += !(g_.abertos >> i & 1);
    return n > NA_TELA ? n - NA_TELA : 0;
}

int Cristais::centro(uint32_t passos) const {
    int q[NA_TELA];
    const int n = lista(passos, q);
    for (int i = 0; i < n; i++)
        if (q[i] == g_.centro) return q[i];
    return n ? q[0] : -1;
}

int Cristais::enchendo(uint32_t passos) const {
    const int c = centro(passos);
    if (c < 0 || !cheio(c)) return c;
    int q[NA_TELA];
    const int n = lista(passos, q);
    for (int i = 0; i < n; i++)
        if (!cheio(q[i])) return q[i];
    return -1;
}

void Cristais::andar(uint32_t novos, uint32_t antes) {
    while (novos) {
        const int i = enchendo(antes);
        // Um cristal ganho no meio do caminho já recebe os passos seguintes.
        const int g = ganhos(antes);
        uint32_t agora = novos;
        if (g < CRISTAIS && tabela().com[g] - antes < agora) agora = tabela().com[g] - antes;
        if (i >= 0) {
            const uint32_t falta = uint32_t(cristal(i).pede - g_.carga[i]);
            if (falta < agora) agora = falta;
            g_.carga[i] = uint16_t(g_.carga[i] + agora);
        }
        antes += agora;
        novos -= agora;
    }
}

void Cristais::limpar() {
    const uint64_t s = g_.segredo;
    g_ = {};
    g_.segredo = s;
}

}  // namespace jornada
