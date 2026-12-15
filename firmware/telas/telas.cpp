#include "telas.h"

#include <cmath>
#include <cstdio>
#include <new>

namespace telas {

using contratos::Registro;
using contratos::Tipo;
using desenho::Cor;

namespace {

constexpr float C = 206.f, PI = 3.14159265f;
constexpr float D_MINI = 108.f, D_GRANDE = 184.f, Y_GRANDE = 130.f, Y_USAR = 362.f;

constexpr Cor PRETO{0, 0, 0}, BRANCO{255, 255, 255}, CINZA{150, 156, 175}, ESTRELA{120, 130, 170};
constexpr Cor DESTAQUE{255, 214, 102}, VAZIO{28, 31, 44};

// Lugares dos 7 rostinhos: um no meio e seis em volta.
void lugar(int i, float& x, float& y) {
    x = C, y = C - 6;
    if (i == 0) return;
    const float a = (-120.f + 60.f * float(i - 1)) * PI / 180;
    x += 124 * std::cos(a), y += 124 * std::sin(a);
}

const char* nome_nivel(int n) {
    static const char* const N[] = {"Comum", "Incomum", "Raro", "Épico", "Lendário"};
    return n >= 0 && n < 5 ? N[n] : "";
}

const char* nome_tipo(Tipo t) {
    switch (t) {
        case Tipo::Nativo: return "Nativo";
        case Tipo::Ovo: return "Chocado";
        case Tipo::Filho: return "Filho";
        case Tipo::Amigo: return "Amigo";
    }
    return "";
}

// Texto centralizado que cabe em `max` de largura: encolhe a letra se precisar.
void texto_que_cabe(Papel& p, const char* t, float y, float altura, float max, Cor cor, float alfa = 1.f) {
    const float w = Papel::largura_do_texto(t, altura);
    p.texto(t, C, y, w > max ? altura * max / w : altura, cor, alfa);
}

}  // namespace

int paginas(int quantos) { return quantos <= 0 ? 1 : (quantos + POR_PAGINA - 1) / POR_PAGINA; }

int vaga_na_posicao(const colecao::Colecao& c, int posicao) {
    if (posicao < 0) return -1;
    for (int i = 0; i < c.capacidade(); i++)
        if (c.em(i) && posicao-- == 0) return i;
    return -1;
}

int lugar_em(float px, float py) {
    for (int i = 0; i < POR_PAGINA; i++) {
        float x, y;
        lugar(i, x, y);
        if (std::hypot(px - x, py - y) <= D_MINI / 2 + 6) return i;
    }
    return -1;
}

bool no_usar_rosto(float x, float y) { return std::fabs(x - C) < 120 && std::fabs(y - Y_USAR) < 28; }

// ---- Pintor ----

Pintor::Pintor(const nebulosa::Pacote& pacote, int largura_tela, void* (*reservar)(size_t))
    : pacote_(pacote), w_(largura_tela) {
    const int lado = int(D_MINI * float(w_) / 412), lado_g = int(D_GRANDE * float(w_) / 412);
    void* p = reservar(sizeof(Papel));
    void* c = reservar(sizeof(nebulosa::Cena));
    nascido_ = static_cast<nebulosa::Nascido*>(reservar(sizeof(nebulosa::Nascido)));
    anim_ = reservar(sizeof(nebulosa::Animador));
    quadro_ = reservar(desenho::Quadro::bytes_necessarios(lado_g, lado_g));
    if (p) papel_ = new (p) Papel();
    if (c) cena_ = new (c) nebulosa::Cena();
    pronto_ = papel_ && cena_ && nascido_ && anim_ && quadro_;
    for (int i = 0; i <= GUARDADAS; i++) {
        Miniatura& m = i < GUARDADAS ? mini_[i] : grande_;
        m.lado = i < GUARDADAS ? lado : lado_g;
        m.px = static_cast<uint16_t*>(reservar(size_t(m.lado) * size_t(m.lado) * 2));
        pronto_ = pronto_ && m.px;
    }
}

void Pintor::dar_dono(Miniatura& m, const Registro& r) {
    const bool cinza = !(r.flags & contratos::MEU);
    if (m.uso && m.dna == r.dna && m.arquetipo == r.arquetipo && m.linha == r.linha && m.cinza == cinza) return;
    m.feita = false;
    m.dna = r.dna, m.arquetipo = r.arquetipo, m.linha = r.linha, m.cinza = cinza;
    m.nivel = -1;
}

int Pintor::pedir(const Registro& r) {
    const bool cinza = !(r.flags & contratos::MEU);
    int k = 0;
    for (int i = 0; i < GUARDADAS; i++) {
        const Miniatura& m = mini_[i];
        if (m.uso && m.dna == r.dna && m.arquetipo == r.arquetipo && m.linha == r.linha && m.cinza == cinza) {
            k = i;
            break;
        }
        if (m.uso < mini_[k].uso) k = i;
    }
    dar_dono(mini_[k], r);
    mini_[k].uso = ++relogio_;
    return k;
}

const nebulosa::Cena* Pintor::rosto_de(const Registro& r) {
    char codigo[16];
    contratos::codigo_do_dna(r.dna, codigo);
    if (r.arquetipo >= pacote_.n_arquetipos || r.linha >= nebulosa::N_EDICOES ||
        nebulosa::nascer(pacote_, codigo, r.arquetipo, r.linha, *nascido_))
        return nullptr;
    auto* a = new (anim_) nebulosa::Animador(nascido_->b, 1);
    a->passo(1.f / 60);
    a->montar(*cena_);
    a->~Animador();
    return cena_;
}

void Pintor::fazer(Miniatura& m) {
    const int n = m.lado * m.lado;
    m.feita = true;  // se não der para nascer, fica o círculo vazio
    for (int k = 0; k < n; k++) m.px[k] = 0;
    Registro r;
    r.dna = m.dna, r.arquetipo = m.arquetipo, r.linha = m.linha;
    if (!rosto_de(r)) return;
    m.nivel = nascido_->nivel;
    desenho::Quadro q(m.lado, m.lado, quadro_);
    q.definir_escala(float(m.lado) / 412);
    q.limpar(cena_->fundo);
    desenho::desenhar_lista(q, cena_->lista());
    q.cantos_redondos();
    q.para_rgb565(m.px);
    if (!m.cinza) return;
    for (int k = 0; k < n; k++) {
        const uint16_t v = uint16_t(m.px[k] << 8 | m.px[k] >> 8);
        const int luz = ((v >> 11) * 8 * 77 + (v >> 5 & 63) * 4 * 150 + (v & 31) * 8 * 29) >> 8;
        const uint16_t g = uint16_t(luz >> 3 << 11 | luz >> 2 << 5 | luz >> 3);
        m.px[k] = uint16_t(g << 8 | g >> 8);
    }
}

void Pintor::antecipar(const colecao::Colecao* c, int pagina) {
    if (!c || pagina < 0) return;
    for (int i = 0; i < POR_PAGINA; i++) {
        const Registro* r = c->em(vaga_na_posicao(*c, pagina * POR_PAGINA + i));
        if (r) pedir(*r);
    }
}

Pintor::Feito Pintor::preparar_um() {
    if (ver_grande_ && !grande_.feita) return fazer(grande_), Feito::AVista;
    for (int i = 0; i < n_postos_; i++)
        if (!mini_[postos_[i].mini].feita) return fazer(mini_[postos_[i].mini]), Feito::AVista;
    for (auto& m : mini_)
        if (m.uso && !m.feita) return fazer(m), Feito::Escondido;
    return Feito::Nada;
}

void Pintor::colar(uint16_t* quadro) const {
    const float e = float(w_) / 412;
    const auto por = [&](const Miniatura& m, float x, float y) {
        if (!m.feita) return;
        const int x0 = int(x * e) - m.lado / 2, y0 = int(y * e) - m.lado / 2;
        for (int j = 0; j < m.lado; j++) {
            const uint16_t* de = m.px + j * m.lado;
            uint16_t* para = quadro + (y0 + j) * w_ + x0;
            for (int i = 0; i < m.lado; i++)
                if (de[i]) para[i] = de[i];  // preto = fora do rostinho
        }
    };
    if (ver_grande_) por(grande_, C, Y_GRANDE);
    for (int i = 0; i < n_postos_; i++) por(mini_[postos_[i].mini], postos_[i].x, postos_[i].y);
}

const Papel& Pintor::constelacao(const colecao::Colecao* c, int pagina, int card) {
    Papel& p = *papel_;
    p.limpar(PRETO);
    n_postos_ = 0;
    const Registro* r = c ? c->em(card) : nullptr;
    ver_grande_ = r != nullptr;
    char t[40];
    if (r) {  // card
        dar_dono(grande_, *r);
        grande_.uso = 1;
        const bool meu = r->flags & contratos::MEU, ativo = r->flags & contratos::ATIVO;
        p.disco(C, Y_GRANDE, D_GRANDE / 2, VAZIO);
        p.anel(C, Y_GRANDE, D_GRANDE / 2 + 5, 4, ativo ? DESTAQUE : meu ? ESTRELA : CINZA);
        contratos::codigo_do_dna(r->dna, t);
        texto_que_cabe(p, t, 258, 24, 290, BRANCO);
        if (r->arquetipo < pacote_.n_arquetipos)
            texto_que_cabe(p, pacote_.arquetipos[r->arquetipo].id, 294, 17, 250, CINZA);
        const char* nivel = grande_.feita ? nome_nivel(grande_.nivel) : "";
        std::snprintf(t, sizeof(t), "%s%s%s", nome_tipo(r->tipo), *nivel ? " - " : "", nivel);
        texto_que_cabe(p, t, 324, 17, 240, CINZA);
        if (ativo) p.texto("Ativo", C, Y_USAR, 18, DESTAQUE);
        else if (meu) p.texto("Usar rosto", C, Y_USAR, 18, BRANCO);
    } else {
        const int n = c ? c->quantos() : 0, inicio = pagina * POR_PAGINA;
        float x, y, ux = 0, uy = 0;
        for (int i = 0; i < POR_PAGINA && inicio + i < n; i++) {  // os riscos que ligam os rostinhos
            lugar(i, x, y);
            if (i) p.risco(ux, uy, x, y, 2.5f, ESTRELA, .6f);
            ux = x, uy = y;
        }
        for (int i = 0; i < POR_PAGINA; i++) {
            lugar(i, x, y);
            const int vaga = c ? vaga_na_posicao(*c, inicio + i) : -1;
            const Registro* q = vaga >= 0 ? c->em(vaga) : nullptr;
            if (!q) {
                p.disco(x, y, 3.5f, ESTRELA, .7f);  // lugar vazio: uma estrelinha
                continue;
            }
            p.disco(x, y, D_MINI / 2, VAZIO);  // enquanto o rostinho não fica pronto
            if (q->flags & contratos::ATIVO) p.anel(x, y, D_MINI / 2 + 4, 4, DESTAQUE);
            postos_[n_postos_++] = {pedir(*q), x, y};
        }
        if (n > POR_PAGINA) {
            std::snprintf(t, sizeof(t), "%d/%d", pagina + 1, paginas(n));
            p.texto(t, C, 388, 13, CINZA);
        }
    }
    return p;
}

// Letra escura ou branca: a que der mais contraste com a cor do DNA.
static Cor tinta_sobre(Cor f) {
    return f.r * 299 + f.g * 587 + f.b * 114 > 140000 ? Cor{20, 20, 28} : BRANCO;
}

const Papel& Pintor::relogio(Cor fundo, int h, int m) {
    Papel& p = *papel_;
    p.limpar(fundo);
    char t[16] = "--:--";
    if (h >= 0) std::snprintf(t, sizeof(t), "%02d:%02d", h, m);
    texto_que_cabe(p, t, C, 96, 320, tinta_sobre(fundo));
    return p;
}

const Papel& Pintor::eu(const nebulosa::Nascido& n, const Registro* reg, Parte parte, const char* versao, int dias) {
    Papel& p = *papel_;
    const Cor f = n.b.fundo;
    p.limpar(f);
    const Cor tinta = tinta_sobre(f);

    // onde estamos: quatro pedacinhos de arco na borda direita
    for (int i = 0; i < int(Parte::N); i++) {
        const float a = -27.f + 18.f * float(i);
        p.arco(C, C, 190, a - 6, a + 6, 7, tinta, i == int(parte) ? 1.f : .28f);
    }
    switch (parte) {
        case Parte::Dados:
            p.texto("Dados", C, 70, 17, tinta, .7f);
            texto_que_cabe(p, n.codigo, 140, 27, 300, tinta);
            texto_que_cabe(p, pacote_.arquetipos[n.arquetipo].id, 196, 24, 290, tinta);
            p.texto(nome_nivel(n.nivel), C, 250, 24, tinta);
            p.texto(reg ? nome_tipo(reg->tipo) : "De teste", C, 304, 24, tinta);
            break;
        case Parte::Diario:
            p.texto("Diário", C, 70, 17, tinta, .7f);
            for (int i = 0; i < 4; i++) {  // brilho de nascimento
                const float a = float(i) * PI / 4, g = i % 2 ? 22.f : 42.f;
                const float dx = g * std::cos(a), dy = g * std::sin(a);
                p.risco(C - dx, 176 - dy, C + dx, 176 + dy, 7, tinta);
            }
            p.texto("Nasceu", C, 270, 30, tinta);
            if (dias >= 0) {
                char t[32] = "Hoje";
                if (dias == 1) std::snprintf(t, sizeof(t), "Ontem");
                if (dias > 1) std::snprintf(t, sizeof(t), "Há %d dias", dias);
                p.texto(t, C, 318, 20, tinta, .8f);
            }
            break;
        case Parte::Dono:
            p.texto("Dono", C, 70, 17, tinta, .7f);
            p.anel(C, 152, 26, 8, tinta);  // uma pessoa
            p.arco(C, 244, 50, 198, 342, 8, tinta);
            p.texto("Livre", C, 286, 30, tinta);
            break;
        case Parte::Ajustes: {
            p.texto("Ajustes", C, 70, 17, tinta, .7f);
            static const char* const ITENS[] = {"Volume", "Vibração", "Toque", "Encontros", "Wi-Fi"};
            for (int i = 0; i < 5; i++)  // apagados: ainda não funcionam
                p.texto(ITENS[i], C, 122.f + 42.f * float(i), 21, tinta, .45f);
            texto_que_cabe(p, versao, 344, 14, 200, tinta);
            break;
        }
        case Parte::N: break;
    }
    return p;
}

}  // namespace telas
