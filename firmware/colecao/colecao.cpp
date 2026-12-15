#include "colecao.h"

namespace colecao {

using contratos::Registro;

void Colecao::carregar() {
    quantos_ = ilegiveis_ = 0;
    ativo_ = -1;
    int primeiro_meu = -1;
    for (int i = 0; i < cap_; i++) {
        uint8_t b[contratos::TAM_REGISTRO];
        Vaga& v = vagas_[i];
        v = Vaga();
        const Leitura l = mem_.ler(i, b);
        if (l == Leitura::Vazia) continue;
        if (l == Leitura::Falhou || !contratos::ler(b, v.r)) {
            v.estado = Vaga::Ilegivel;
            ilegiveis_++;
            continue;
        }
        v.estado = Vaga::Ocupada;
        v.r.flags &= uint8_t(~contratos::ATIVO);
        quantos_++;
        if (primeiro_meu < 0 && (v.r.flags & contratos::MEU)) primeiro_meu = i;
    }
    const int guardado = mem_.ler_ativo();
    const Registro* r = em(guardado);
    marcar_ativo(r && (r->flags & contratos::MEU) ? guardado : primeiro_meu);
}

const Registro* Colecao::em(int vaga) const {
    return vaga >= 0 && vaga < cap_ && vagas_[vaga].estado == Vaga::Ocupada ? &vagas_[vaga].r : nullptr;
}

int Colecao::achar(uint32_t dna, uint8_t linha, uint32_t origem) const {
    for (int i = 0; i < cap_; i++) {
        const Registro* r = em(i);
        if (r && r->dna == dna && r->linha == linha && r->origem == origem) return i;
    }
    return -1;
}

int Colecao::adicionar(const Registro& r) {
    for (int i = 0; i < cap_; i++) {
        if (vagas_[i].estado != Vaga::Livre) continue;
        if (!gravar(i, r)) return -1;
        vagas_[i].estado = Vaga::Ocupada;
        quantos_++;
        return i;
    }
    return -1;
}

bool Colecao::mudar(int vaga, const Registro& r) {
    if (!em(vaga)) return false;
    if (vaga == ativo_ && !(r.flags & contratos::MEU)) return false;  // o rosto ativo é sempre seu
    return gravar(vaga, r);
}

bool Colecao::ativar(int vaga) {
    const Registro* r = em(vaga);
    if (!r || !(r->flags & contratos::MEU) || !mem_.gravar_ativo(vaga)) return false;
    marcar_ativo(vaga);
    return true;
}

bool Colecao::gravar(int vaga, const Registro& r) {
    Registro limpo = r;
    limpo.flags &= uint8_t(~contratos::ATIVO);
    uint8_t b[contratos::TAM_REGISTRO];
    contratos::escrever(limpo, b);
    Registro conferido;
    if (!contratos::ler(b, conferido)) return false;  // campo fora da tabela: não grava
    if (!mem_.gravar(vaga, b)) return false;
    vagas_[vaga].r = conferido;
    if (vaga == ativo_) vagas_[vaga].r.flags |= contratos::ATIVO;
    return true;
}

void Colecao::marcar_ativo(int vaga) {
    if (ativo_ >= 0) vagas_[ativo_].r.flags &= uint8_t(~contratos::ATIVO);
    ativo_ = vaga;
    if (vaga >= 0) vagas_[vaga].r.flags |= contratos::ATIVO;
}

}  // namespace colecao
