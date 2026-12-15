// Teste da coleção (Constelação) no PC, com uma memória de mentira que cai no meio do trabalho.
// A gravação inteira-ou-nada de verdade é do NVS e se confere na placa (comando `colecao tortura`).
#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include <vector>

#include "colecao.h"

namespace {

using namespace colecao;
using contratos::Registro;
using Bytes = std::vector<uint8_t>;

int falhas = 0;
void confere(bool ok, const std::string& o_que) {
    std::printf("  %-6s %s\n", ok ? "OK" : "FALHOU", o_que.c_str());
    if (!ok) falhas++;
}

struct Falsa : Memoria {
    std::map<int, Bytes> dados;
    int ativo = -1;
    int restam = 1 << 30;         // gravações até a energia cair
    bool completa_ultima = false;  // a que caiu chegou a valer, mas ninguém soube
    bool pode(bool& vale) {
        if (restam > 0) return restam--, vale = true;
        vale = completa_ultima && restam == 0;
        restam = -1;
        return false;
    }
    Leitura ler(int v, uint8_t b[32]) override {
        const auto it = dados.find(v);
        if (it == dados.end()) return Leitura::Vazia;
        if (it->second.size() != 32) return Leitura::Falhou;
        std::memcpy(b, it->second.data(), 32);
        return Leitura::Boa;
    }
    bool gravar(int v, const uint8_t b[32]) override {
        bool vale;
        const bool ok = pode(vale);
        if (vale) dados[v] = Bytes(b, b + 32);
        return ok;
    }
    int ler_ativo() override { return ativo; }
    bool gravar_ativo(int v) override {
        bool vale;
        const bool ok = pode(vale);
        if (vale) ativo = v;
        return ok;
    }
};

Registro bicho(uint32_t dna, bool meu = true) {
    Registro r;
    r.dna = dna;
    r.flags = meu ? contratos::MEU : 0;
    r.origem = 7;
    return r;
}

int ativos(const Colecao& c) {
    int n = 0;
    for (int i = 0; i < c.capacidade(); i++)
        if (const Registro* r = c.em(i)) n += (r->flags & contratos::ATIVO) != 0;
    return n;
}

void basico() {
    std::printf("1. Guardar e voltar\n");
    Falsa m;
    std::vector<Vaga> v(300), w(300);
    Colecao c(m, v.data(), 300);
    c.carregar();
    confere(c.quantos() == 0 && c.ativo() == -1, "comeca vazia");
    bool ok = true;
    for (int i = 0; i < 300; i++) ok &= c.adicionar(bicho(1000 + i, i % 3 == 0)) == i;
    confere(ok && c.quantos() == 300, "guarda 300");
    confere(c.adicionar(bicho(1)) == -1 && c.quantos() == 300, "cheia: recusa o 301");
    confere(c.ativar(3) && !c.ativar(4) && c.ativo() == 3, "so um bichinho seu vira rosto");
    Registro r = *c.em(4);
    r.contador = 9;
    confere(c.mudar(4, r) && !c.mudar(3, bicho(5, false)), "muda um registro; o ativo nao deixa de ser seu");
    Registro ruim = bicho(5);
    ruim.linha = 9;
    confere(!c.mudar(6, ruim) && c.em(6)->dna == 1006, "recusa registro invalido");
    Colecao d(m, w.data(), 300);
    d.carregar();
    ok = d.quantos() == 300 && d.ativo() == 3 && ativos(d) == 1 && d.em(4)->contador == 9;
    for (int i = 0; i < 300; i++) ok &= d.em(i) && d.em(i)->dna == uint32_t(1000 + i);
    confere(ok, "religou: volta tudo, com um ativo");
    confere(d.achar(1010, 0, 7) == 10 && d.achar(1010, 1, 7) == -1 && d.achar(1010, 0, 8) == -1,
            "acha por DNA, linha e origem");
}

void estragados() {
    std::printf("2. Registros que nao da para ler\n");
    Falsa m;
    std::vector<Vaga> v(4);
    Colecao c(m, v.data(), 4);
    c.carregar();
    for (int i = 0; i < 3; i++) c.adicionar(bicho(10 + i));
    c.ativar(1);
    m.dados[1][0] = 2;     // formato do futuro
    m.dados[2].resize(5);  // tamanho errado
    const auto antes = m.dados;
    c.carregar();
    confere(c.quantos() == 1 && c.ilegiveis() == 2 && !c.em(1), "conta, mas nao mostra");
    confere(c.ativo() == 0, "o ativo sumiu: usa o primeiro que e seu");
    confere(c.adicionar(bicho(20)) == 3 && m.dados[1] == antes.at(1) && m.dados[2] == antes.at(2), "nao escreve por cima");
    m.ativo = 999;
    c.carregar();
    confere(c.ativo() == 0, "ativo fora da lista nao derruba");
}

// Roda sempre o mesmo roteiro, cortando a energia em cada gravação possível.
void quedas() {
    std::printf("3. Queda de energia em cada gravacao\n");
    bool ok = true;
    int cortes = 0;
    for (int completa = 0; completa < 2; completa++)
        for (int corte = 0; corte < 40; corte++, cortes++) {
            Falsa m;
            m.restam = corte;
            m.completa_ultima = completa != 0;
            std::vector<Vaga> v(20), w(20);
            Colecao c(m, v.data(), 20);
            c.carregar();
            int feitos = 0;  // o que a coleção garantiu que gravou
            int ativo = -1;
            for (int i = 0; i < 20 && m.restam >= 0; i++) {
                if (c.adicionar(bicho(100 + i)) == i) feitos++;
                if (m.restam >= 0 && c.ativar(i)) ativo = i;
            }
            Colecao d(m, w.data(), 20);  // religou
            d.carregar();
            ok &= d.ilegiveis() == 0 && d.quantos() >= feitos && d.quantos() <= feitos + 1;
            for (int i = 0; i < d.quantos(); i++) ok &= d.em(i) && d.em(i)->dna == uint32_t(100 + i);
            ok &= ativos(d) == (d.quantos() ? 1 : 0);
            if (ativo >= 0) ok &= d.ativo() == ativo || (completa && d.ativo() == ativo + 1);
        }
    confere(ok, std::to_string(cortes) + " quedas: nada guardado se perde e sempre ha um so ativo");
}

}  // namespace

int main() {
    basico();
    estragados();
    quedas();
    std::printf(falhas ? "FALHOU (%d falhas)\n" : "PASSOU (%d falhas)\n", falhas);
    return falhas ? 1 : 0;
}
