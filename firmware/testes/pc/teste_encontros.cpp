// Teste dos encontros: o cartão estelar, um reencontro por dia, o laço e a coleção quase cheia.
#include <cmath>
#include <cstdio>
#include <cstring>
#include <map>
#include <vector>

#include "encontros.h"
#include "ronda.h"

using namespace encontros;
using colecao::Colecao;
using colecao::Leitura;
using colecao::Vaga;

namespace {

int falhas = 0;
void confere(bool ok, const char* o_que) {
    std::printf("  %-6s %s\n", ok ? "OK" : "FALHOU", o_que);
    if (!ok) falhas++;
}

struct Falsa : colecao::Memoria {
    std::map<int, std::vector<uint8_t>> dados;
    bool funciona = true;
    Leitura ler(int v, uint8_t b[32]) override {
        if (!dados.count(v)) return Leitura::Vazia;
        std::memcpy(b, dados[v].data(), 32);
        return Leitura::Boa;
    }
    bool gravar(int v, const uint8_t b[32]) override {
        if (funciona) dados[v].assign(b, b + 32);
        return funciona;
    }
    int ler_ativo() override { return -1; }
    bool gravar_ativo(int) override { return true; }
};

}  // namespace

int main() {
    Cartao c;
    c.tipo = contratos::Tipo::Ovo;
    c.linha = 1;
    c.arquetipo = 6;
    c.dna = 0x3F9C21E7;
    uint8_t b[TAM_CARTAO];
    escrever(c, b);
    Cartao l;
    confere(ler(b, sizeof(b), 7, l) && l.dna == c.dna && l.linha == 1 && l.arquetipo == 6 && l.tipo == c.tipo, "cartao vai e volta igual");
    confere(!ler(b, sizeof(b) - 1, 7, l) && !ler(b, 0, 7, l), "recusa tamanho errado");
    confere(!ler(b, sizeof(b), 6, l), "recusa arquetipo que nao existe");
    bool responda = true;
    confere(ler(b, sizeof(b), 7, l, &responda) && !responda, "cartao comum nao pede resposta");
    escrever(c, b, true);
    confere(ler(b, sizeof(b), 7, l, &responda) && responda && l.tipo == c.tipo, "cartao de quem dorme pede resposta");
    escrever(c, b);
    {   // Dois toys dormindo, com começos e folgas sorteados: sempre se acham em até uma ronda.
        double pior = 0, ligado = 0;
        uint32_t s = 12345;
        const auto sorte = [&] { return s = s * 1664525u + 1013904223u, double(s >> 8) / 16777216.; };
        for (int n = 0; n < 500; n++) {
            Ronda r[2];
            double t[2] = {0, 40 * sorte()}, achou = -1;
            const double inicio = t[1];
            for (int i = 0; i < 2; i++) r[i].comecar(t[i], sorte());
            while (achou < 0 && t[0] < 3000) {
                const int i = t[0] <= t[1] ? 0 : 1;
                if (r[i].escutando(t[i])) {
                    t[i] += .05;
                    continue;
                }
                const double f = r[i].falta(t[i]);
                t[i] += f < 1 ? 1 : std::ceil(f);  // o sono é em segundos inteiros
                if (r[i].hora_do_oi(t[i], sorte()) && t[i] > inicio && r[1 - i].escutando(t[i])) achou = t[i] - inicio;
            }
            pior = achou < 0 ? 1e9 : std::fmax(pior, achou);
        }
        (void)ligado;
        std::printf("  dormindo, o pior caso foi %.0f s\n", pior);
        confere(pior <= 640, "dois dormindo se acham em uma ronda");
    }
    for (int i : {0, 3, 4, 5, 6}) {
        uint8_t x[TAM_CARTAO];
        std::memcpy(x, b, sizeof(x));
        x[i] = 200;
        confere(!ler(x, sizeof(x), 7, l), "recusa byte estranho");
    }

    constexpr uint32_t HOJE = 1797390000;  // 16/12/2026 à noite em UTC
    constexpr int FUSO = -3 * 3600;
    Falsa m;
    std::vector<Vaga> vagas(60);
    Colecao col(m, vagas.data(), 60);
    col.carregar();
    Vistos v = {};
    confere(encontrar(col, v, c, 0x11223344, HOJE, FUSO) == Resultado::Novo, "o primeiro encontro entra");
    const int vaga = col.achar(c.dna, 1, 0x11223344);
    confere(vaga >= 0 && !(col.em(vaga)->flags & contratos::MEU) && col.em(vaga)->data == HOJE, "carta cinza, com a data");
    confere(!col.ativar(vaga), "nunca vira rosto");
    confere(encontrar(col, v, c, 0x11223344, HOJE + 5, FUSO) == Resultado::Nada, "no mesmo dia nao conta");
    confere(encontrar(col, v, c, 0x11223344, 0, FUSO) == Resultado::Nada, "sem saber a hora nao conta");
    confere(encontrar(col, v, c, 0x11223344, HOJE + 86400, FUSO) == Resultado::Reencontro && col.em(vaga)->contador == 1, "no outro dia conta um");
    confere(encontrar(col, v, c, 0x11223344, HOJE + 86405, FUSO) == Resultado::Nada, "e so um");
    confere(encontrar(col, v, c, 0x11223344, HOJE, FUSO) == Resultado::Nada, "relogio para tras nao conta");
    Vistos vazio = {};
    confere(encontrar(col, vazio, c, 0x11223344, HOJE, FUSO) == Resultado::Nada, "sem a lista de vistos, vale o dia do registro");
    confere(encontrar(col, v, c, 0x55667788, HOJE, FUSO) == Resultado::Novo && col.quantos() == 2, "mesmo DNA em outro aparelho e outra carta");

    Cartao d = c;
    d.dna = 99;
    confere(encontrar(col, v, d, 5, 0, FUSO) == Resultado::Novo, "sem saber a hora, o primeiro entra sem data");
    confere(encontrar(col, v, d, 5, 0, FUSO) == Resultado::Nada, "e nao repete");
    const int sem_data = col.achar(99, 1, 5);
    confere(encontrar(col, v, d, 5, HOJE, FUSO) == Resultado::Anotado && col.em(sem_data)->contador == 0, "acertar a hora nao vira reencontro");
    confere(encontrar(col, v, d, 5, HOJE + 86400, FUSO) == Resultado::Reencontro, "mas no outro dia conta");

    contratos::Registro meu;
    meu.flags = contratos::MEU;
    meu.dna = 7, meu.origem = 9;
    col.adicionar(meu);
    d.dna = 7, d.linha = 0;
    confere(encontrar(col, v, d, 9, HOJE + 9 * 86400, FUSO) == Resultado::Nada, "um bichinho seu nao vira conhecido");

    m.funciona = false;
    d.dna = 1000;
    confere(encontrar(col, v, d, 1, HOJE, FUSO) == Resultado::Falhou && encontrar(col, v, d, 1, HOJE, FUSO) == Resultado::Nada,
            "memoria com problema: tenta uma vez por dia");
    m.funciona = true;
    for (d.dna = 2000; col.quantos() < 60 - RESERVA; d.dna++) encontrar(col, v, d, 1, HOJE, FUSO);
    confere(encontrar(col, v, d, 1, HOJE, FUSO) == Resultado::Cheia && col.quantos() == 60 - RESERVA, "guarda lugar para os seus");
    confere(encontrar(col, v, d, 1, HOJE, FUSO) == Resultado::Nada, "cheia: avisa uma vez por dia");
    confere(!std::strcmp(laco(0), "Conhecido") && !std::strcmp(laco(AMIGO), "Amigo") && !std::strcmp(laco(MELHOR_AMIGO), "Melhor amigo"), "o laco sobe");
    std::printf(falhas ? "RESULTADO: FALHOU (%d)\n" : "RESULTADO: PASSOU\n", falhas);
    return falhas ? 1 : 0;
}
