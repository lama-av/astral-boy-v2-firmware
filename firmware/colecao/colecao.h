// A coleção de bichinhos do aparelho (Constelação): uma lista de vagas, cada uma com um registro
// do contrato C7. C++ puro: a memória de verdade (flash) entra por fora, pela interface Memoria.
//
// Queda de energia: cada mudança é UMA gravação, que a memória precisa fazer inteira ou nada. Por
// isso o rosto ativo é guardado à parte (um número de vaga) e não na marca ATIVO de dois registros.
#pragma once
#include <cstdint>

#include "contratos.h"

namespace colecao {

enum class Leitura : uint8_t { Vazia, Boa, Falhou };

class Memoria {
public:
    virtual ~Memoria() = default;
    virtual Leitura ler(int vaga, uint8_t bytes[contratos::TAM_REGISTRO]) = 0;
    virtual bool gravar(int vaga, const uint8_t bytes[contratos::TAM_REGISTRO]) = 0;  // inteira ou nada
    virtual int ler_ativo() = 0;  // -1 = nenhum
    virtual bool gravar_ativo(int vaga) = 0;
};

struct Vaga {
    // Ilegivel: há algo gravado que este firmware não entende. Não é usada nem apagada.
    enum Estado : uint8_t { Livre, Ocupada, Ilegivel } estado = Livre;
    contratos::Registro r;
};

class Colecao {
public:
    // `vagas` precisa ficar viva enquanto a coleção existir.
    Colecao(Memoria& memoria, Vaga* vagas, int capacidade) : mem_(memoria), vagas_(vagas), cap_(capacidade) {}

    void carregar();

    int capacidade() const { return cap_; }
    int quantos() const { return quantos_; }
    int ilegiveis() const { return ilegiveis_; }
    int ativo() const { return ativo_; }  // -1 = nenhum
    // nullptr se a vaga está livre ou ilegível. A marca ATIVO vem certa.
    const contratos::Registro* em(int vaga) const;
    int achar(uint32_t dna, uint8_t linha, uint32_t origem) const;  // -1 = não tem

    // Só mudam a lista se a gravação deu certo.
    int adicionar(const contratos::Registro& r);  // a vaga, ou -1 (cheia ou falhou)
    bool mudar(int vaga, const contratos::Registro& r);
    bool ativar(int vaga);  // só um bichinho seu vira rosto

private:
    bool gravar(int vaga, const contratos::Registro& r);
    void marcar_ativo(int vaga);

    Memoria& mem_;
    Vaga* vagas_;
    int cap_;
    int quantos_ = 0, ilegiveis_ = 0, ativo_ = -1;
};

}  // namespace colecao
