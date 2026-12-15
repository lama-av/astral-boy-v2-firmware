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
constexpr double ENCOLHER = .18, CRESCER = .24;
constexpr float ZOOM_MIN = .03f;
constexpr float D_MINI = 108.f, D_GRANDE = 184.f;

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

const char* nome(Tela t) {
    static const char* const N[] = {"rosto", "constelacao", "eu"};
    return t < Tela::N ? N[int(t)] : "?";
}

// ---- Navegador ----

float Navegador::zoom(double agora) const {
    const double t = agora - inicio_;
    float z = 1;
    if (tela_ != destino_) z = float(1 - t / ENCOLHER);  // encolhendo a atual
    else if (t < CRESCER) z = float(t / CRESCER);        // crescendo a nova
    if (z >= 1) return 1;
    if (z < 0) z = 0;
    z = z * z * (3 - 2 * z);
    return z < ZOOM_MIN ? ZOOM_MIN : z;
}

void Navegador::ir(Tela t, double agora) {
    mexeu(agora);
    if (t >= Tela::N || t == destino_) return;
    if (tela_ == destino_) inicio_ = agora;  // se já estava encolhendo, só muda o destino
    destino_ = t;
    if (tela_ == destino_) inicio_ = agora - CRESCER;  // desistiu: a atual volta inteira
}

void Navegador::lado(int passo, double agora) {
    const int n = int(Tela::N);
    ir(Tela(((int(destino_) + passo) % n + n) % n), agora);
}

void Navegador::rolar(int passo, int total, double agora) {
    mexeu(agora);
    if (tela_ == Tela::Rosto || card_ >= 0) return;
    int& v = tela_ == Tela::Eu ? parte_ : pagina_;
    if (tela_ == Tela::Eu) total = int(Parte::N);
    v += passo;
    if (v >= total) v = total - 1;
    if (v < 0) v = 0;
}

void Navegador::abrir_card(int vaga, double agora) {
    mexeu(agora);
    if (tela_ == Tela::Constelacao && vaga >= 0) card_ = vaga;
}

void Navegador::fechar_card(double agora) {
    mexeu(agora);
    card_ = -1;
}

void Navegador::passo(double agora) {
    if (tela_ != destino_ && agora - inicio_ >= ENCOLHER) {
        tela_ = destino_;
        inicio_ = agora;
        pagina_ = parte_ = 0;  // toda tela abre no começo
        card_ = -1;
    }
    if (!presa_ && destino_ != Tela::Rosto && agora - ultimo_ >= VOLTA_AO_ROSTO) ir(Tela::Rosto, agora);
}

int paginas(int quantos) { return quantos <= 0 ? 1 : (quantos + POR_PAGINA - 1) / POR_PAGINA; }

int vaga_na_posicao(const colecao::Colecao& c, int posicao) {
    if (posicao < 0) return -1;
    for (int i = 0; i < c.capacidade(); i++)
        if (c.em(i) && posicao-- == 0) return i;
    return -1;
}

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
    for (int i = 0; i <= POR_PAGINA; i++) {
        Miniatura& m = i < POR_PAGINA ? mini_[i] : grande_;
        m.lado = i < POR_PAGINA ? lado : lado_g;
        m.px = static_cast<uint16_t*>(reservar(size_t(m.lado) * size_t(m.lado) * 2));
        pronto_ = pronto_ && m.px;
    }
}

void Pintor::esconder() {
    for (auto& m : mini_) m.d = 0;
    grande_.d = 0;
}

const Papel& Pintor::rosto(const nebulosa::Cena& cena, float zoom) {
    esconder();
    papel_->encolhida(cena.lista(), cena.fundo, zoom);
    return *papel_;
}

void Pintor::pedir(Miniatura& m, const Registro& r, float x, float y, float d, float zoom) {
    const bool cinza = !(r.flags & contratos::MEU);
    if (m.dna != r.dna || m.arquetipo != r.arquetipo || m.linha != r.linha || m.cinza != cinza) m.feita = false;
    m.dna = r.dna, m.arquetipo = r.arquetipo, m.linha = r.linha, m.cinza = cinza;
    m.x = C + (x - C) * zoom, m.y = C + (y - C) * zoom, m.d = d * zoom;
}

bool Pintor::preparar_um() {
    for (int i = 0; i <= POR_PAGINA; i++) {
        Miniatura& m = i == 0 ? grande_ : mini_[i - 1];
        if (m.d <= 0 || m.feita) continue;
        const int n = m.lado * m.lado;
        m.feita = true;  // se não der para nascer, fica o círculo vazio
        m.nivel = -1;
        for (int k = 0; k < n; k++) m.px[k] = 0;
        char codigo[16];
        contratos::codigo_do_dna(m.dna, codigo);
        if (m.arquetipo >= pacote_.n_arquetipos || m.linha >= nebulosa::N_EDICOES ||
            nebulosa::nascer(pacote_, codigo, m.arquetipo, m.linha, *nascido_))
            return true;
        m.nivel = nascido_->nivel;
        auto* a = new (anim_) nebulosa::Animador(nascido_->b, 1);
        a->passo(1.f / 60);
        a->montar(*cena_);
        a->~Animador();
        desenho::Quadro q(m.lado, m.lado, quadro_);
        q.definir_escala(float(m.lado) / 412);
        q.limpar(cena_->fundo);
        desenho::desenhar_lista(q, cena_->lista());
        q.cantos_redondos();
        q.para_rgb565(m.px);
        if (m.cinza)
            for (int k = 0; k < n; k++) {
                const uint16_t v = uint16_t(m.px[k] << 8 | m.px[k] >> 8);
                const int luz = ((v >> 11) * 8 * 77 + (v >> 5 & 63) * 4 * 150 + (v & 31) * 8 * 29) >> 8;
                const uint16_t g = uint16_t(luz >> 3 << 11 | luz >> 2 << 5 | luz >> 3);
                m.px[k] = uint16_t(g << 8 | g >> 8);
            }
        return true;
    }
    return false;
}

void Pintor::colar(uint16_t* quadro) const {
    const float e = float(w_) / 412;
    for (int i = 0; i <= POR_PAGINA; i++) {
        const Miniatura& m = i < POR_PAGINA ? mini_[i] : grande_;
        const int d = int(m.d * e + .01f);
        if (d < 2 || !m.feita) continue;
        const int x0 = int(m.x * e) - d / 2, y0 = int(m.y * e) - d / 2;
        for (int y = 0; y < d; y++) {
            if (y0 + y < 0 || y0 + y >= w_) continue;
            const uint16_t* de = m.px + (y * m.lado / d) * m.lado;
            uint16_t* para = quadro + (y0 + y) * w_;
            for (int x = 0; x < d; x++) {
                const uint16_t v = de[x * m.lado / d];
                if (v && x0 + x >= 0 && x0 + x < w_) para[x0 + x] = v;  // preto = fora do rostinho
            }
        }
    }
}

const Papel& Pintor::constelacao(const colecao::Colecao* c, int pagina, int card, float zoom) {
    Papel& p = *papel_;
    p.limpar(PRETO);
    esconder();
    const Registro* r = c ? c->em(card) : nullptr;
    char t[40];
    if (r) {  // card
        pedir(grande_, *r, C, 130, D_GRANDE, zoom);
        const bool meu = r->flags & contratos::MEU, ativo = r->flags & contratos::ATIVO;
        p.disco(C, 130, D_GRANDE / 2, VAZIO);
        p.anel(C, 130, D_GRANDE / 2 + 5, 4, ativo ? DESTAQUE : meu ? ESTRELA : CINZA);
        contratos::codigo_do_dna(r->dna, t);
        texto_que_cabe(p, t, 258, 24, 290, BRANCO);
        if (r->arquetipo < pacote_.n_arquetipos)
            texto_que_cabe(p, pacote_.arquetipos[r->arquetipo].id, 294, 17, 250, CINZA);
        const char* nivel = grande_.feita ? nome_nivel(grande_.nivel) : "";
        std::snprintf(t, sizeof(t), "%s%s%s", nome_tipo(r->tipo), *nivel ? " - " : "", nivel);
        texto_que_cabe(p, t, 324, 17, 240, CINZA);
        if (ativo) p.texto("Ativo", C, 362, 18, DESTAQUE);
        else if (meu) p.texto("Usar rosto", C, 362, 18, BRANCO);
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
            pedir(mini_[i], *q, x, y, D_MINI, zoom);
        }
        if (n > POR_PAGINA) {
            std::snprintf(t, sizeof(t), "%d/%d", pagina + 1, paginas(n));
            p.texto(t, C, 388, 13, CINZA);
        }
    }
    if (zoom < 1) p.encolher(zoom);
    return p;
}

const Papel& Pintor::eu(const nebulosa::Nascido& n, const Registro* reg, Parte parte, const char* versao, float zoom) {
    Papel& p = *papel_;
    esconder();
    const Cor f = n.b.fundo;
    p.limpar(f);
    // letra escura ou branca: a que der mais contraste com a cor do DNA
    const bool claro = f.r * 299 + f.g * 587 + f.b * 114 > 140000;
    const Cor tinta = claro ? Cor{20, 20, 28} : BRANCO;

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
    if (zoom < 1) p.encolher(zoom);
    return p;
}

}  // namespace telas
