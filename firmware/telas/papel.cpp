#include "papel.h"

#include <cmath>

namespace telas {

namespace {

using desenho::Cor;
constexpr float C = 206.f, PI = 3.14159265f;

// A letra: riscos de ponta redonda numa grade (x de 0 a a, y de 0 em cima a c embaixo, em hexa).
// Cada par é um ponto; "q" antes do par = ponto de controle de uma curva; espaço = levanta a caneta.
struct Letra {
    char c;
    const char* riscos;
};
const Letra LETRAS[] = {
    {'A', "0c408c 1878"},
    {'B', "060050q8083q865606 56q8689q8c5c0c06"},
    {'C', "82q8040q000408q0c4cq8c8a"},
    {'D', "000c3cq8c8884q803000"},
    {'E', "70000c7c 0666"},
    {'F', "70000c 0666"},
    {'G', "82q8040q000408q0c4cq8c888757"},
    {'H', "000c 808c 0686"},
    {'I', "000c"},
    {'J', "6068q6c3cq0c09"},
    {'K', "000c 8007 358c"},
    {'L', "000c7c"},
    {'M', "0c0058a0ac"},
    {'N', "0c008c80"},
    {'O', "40q000408q0c4cq8c8884q8040"},
    {'P', "0c0050q808384q875707"},
    {'Q', "40q000408q0c4cq8c8884q8040 598d"},
    {'R', "0c0050q808384q875707 478c"},
    {'S', "82q8040q0003q0646q8689q8c4cq0c0a"},
    {'T', "0080 404c"},
    {'U', "0008q0c4cq8c8880"},
    {'V', "004c80"},
    {'W', "002c537ca0"},
    {'X', "008c 800c"},
    {'Y', "004680 464c"},
    {'Z', "00800c8c"},
    {'0', "40q000408q0c4cq8c8884q8040"},
    {'1', "03303c"},
    {'2', "03q0040q8083q860c8c"},
    {'3', "02q0040q8083q8646 46q8689q8c4cq0c0a"},
    {'4', "6c600888"},
    {'5', "70000545q8588q8c4cq0c0a"},
    {'6', "72q7040q000408q0c4cq8c89q8545q0508"},
    {'7', "00803c"},
    {'8', "46q0603q0040q8083q8646q0609q0c4cq8c89q8646"},
    {'9', "1aq1c4cq8c8884q8040q0003q0747q8784"},
    {'-', "0757"},
    {'.', "0b0c"},
    {':', "0304 0a0b"},
    {'/', "0c60"},
};

int hexa(char c) { return c <= '9' ? c - '0' : c - 'a' + 10; }

const char* riscos_de(char c) {
    for (const Letra& l : LETRAS)
        if (l.c == c) return l.riscos;
    return nullptr;
}

int largura_da_letra(const char* r) {
    int m = 0;
    for (; *r; r++) {
        if (*r == 'q' || *r == ' ') continue;
        if (hexa(*r) > m) m = hexa(*r);
        r++;
    }
    return m;
}

// Próxima letra do texto UTF-8: sem acento e em maiúscula, e o acento à parte (' ^ ~ ou , = cedilha).
char proxima(const char*& t, char& acento) {
    acento = 0;
    const uint8_t a = uint8_t(*t++);
    if (a == 0xC3 && *t) {
        switch (uint8_t(*t++) & ~0x20) {  // minúsculas = maiúsculas + 0x20
            case 0x81: acento = '\''; return 'A';
            case 0x82: acento = '^'; return 'A';
            case 0x83: acento = '~'; return 'A';
            case 0x87: acento = ','; return 'C';
            case 0x89: acento = '\''; return 'E';
            case 0x8A: acento = '^'; return 'E';
            case 0x8D: acento = '\''; return 'I';
            case 0x93: acento = '\''; return 'O';
            case 0x94: acento = '^'; return 'O';
            case 0x95: acento = '~'; return 'O';
            case 0x9A: acento = '\''; return 'U';
            default: return ' ';
        }
    }
    return a >= 'a' && a <= 'z' ? char(a - 32) : char(a);
}

constexpr float ENTRE_LETRAS = 4.2f, ESPACO = 5.f;  // na grade da letra

}  // namespace

void Papel::limpar(Cor fundo) {
    n_pontos_ = n_contornos_ = n_caminhos_ = n_formas_ = ini_contorno_ = ini_caminho_ = 0;
    estourou_ = false;
    fundo_ = fundo;
}

void Papel::ponto(float x, float y) {
    if (n_pontos_ < MAX_PONTOS) pontos_[n_pontos_++] = {x, y};
    else estourou_ = true;
}

void Papel::fechar_contorno(bool fechado) {
    if (n_pontos_ == ini_contorno_) return;
    if (n_contornos_ < MAX_CONTORNOS)
        contornos_[n_contornos_++] = {pontos_ + ini_contorno_, n_pontos_ - ini_contorno_, fechado};
    else estourou_ = true;
    ini_contorno_ = n_pontos_;
}

int Papel::fechar_caminho() {
    if (n_caminhos_ >= MAX_CAMINHOS) {
        estourou_ = true;
        return 0;
    }
    caminhos_[n_caminhos_] = {uint16_t(ini_caminho_), uint16_t(n_contornos_ - ini_caminho_)};
    ini_caminho_ = n_contornos_;
    return n_caminhos_++;
}

void Papel::preencher(int caminho, Cor cor, float alfa) {
    if (n_formas_ < MAX_FORMAS)
        formas_[n_formas_++] = {desenho::Tipo::Preencher, uint16_t(caminho), cor, alfa, 0.f, false, 0, {-1, -1}};
    else estourou_ = true;
}

void Papel::tracar(int caminho, float largura, Cor cor, float alfa) {
    if (n_formas_ < MAX_FORMAS)
        formas_[n_formas_++] = {desenho::Tipo::Traco, uint16_t(caminho), cor, alfa, largura, true, 0, {-1, -1}};
    else estourou_ = true;
}

void Papel::disco(float x, float y, float raio, Cor cor, float alfa) {
    const int n = raio < 12 ? 16 : raio < 80 ? 48 : 96;
    for (int i = 0; i < n; i++) ponto(x + raio * std::cos(2 * PI * i / n), y + raio * std::sin(2 * PI * i / n));
    fechar_contorno(true);
    preencher(fechar_caminho(), cor, alfa);
}

void Papel::anel(float x, float y, float raio, float largura, Cor cor, float alfa) {
    const int n = raio < 80 ? 48 : 96;
    for (int i = 0; i < n; i++) ponto(x + raio * std::cos(2 * PI * i / n), y + raio * std::sin(2 * PI * i / n));
    fechar_contorno(true);
    tracar(fechar_caminho(), largura, cor, alfa);
}

void Papel::arco(float x, float y, float raio, float a0, float a1, float largura, Cor cor, float alfa) {
    const int n = 2 + int(std::fabs(a1 - a0) / 5);
    for (int i = 0; i <= n; i++) {
        const float a = (a0 + (a1 - a0) * i / n) * PI / 180;
        ponto(x + raio * std::cos(a), y + raio * std::sin(a));
    }
    fechar_contorno(false);
    tracar(fechar_caminho(), largura, cor, alfa);
}

void Papel::risco(float x0, float y0, float x1, float y1, float largura, Cor cor, float alfa) {
    ponto(x0, y0);
    ponto(x1, y1);
    fechar_contorno(false);
    tracar(fechar_caminho(), largura, cor, alfa);
}

float Papel::largura_do_texto(const char* t, float altura) {
    float w = 0;
    while (*t) {
        char ac;
        const char* r = riscos_de(proxima(t, ac));
        w += r ? largura_da_letra(r) + ENTRE_LETRAS : ESPACO;
    }
    return (w > 0 ? w - ENTRE_LETRAS : 0) * altura / 12;
}

void Papel::texto(const char* t, float x, float y, float altura, Cor cor, float alfa) {
    const float e = altura / 12, topo = y - altura / 2;
    float px = x - largura_do_texto(t, altura) / 2;
    while (*t) {
        char ac;
        const char* r = riscos_de(proxima(t, ac));
        if (!r) {
            px += ESPACO * e;
            continue;
        }
        const float w = float(largura_da_letra(r)), m = w / 2;
        auto por = [&](float gx, float gy) { ponto(px + gx * e, topo + gy * e); };
        float ux = 0, uy = 0;
        for (const char* s = r; *s;) {
            if (*s == ' ') {
                fechar_contorno(false);
                s++;
                continue;
            }
            const bool curva = *s == 'q';
            if (curva) s++;
            const float ax = float(hexa(s[0])), ay = float(hexa(s[1]));
            s += 2;
            if (!curva) {
                por(ax, ay);
                ux = ax, uy = ay;
                continue;
            }
            const float bx = float(hexa(s[0])), by = float(hexa(s[1]));
            s += 2;
            for (int i = 1; i <= 8; i++) {
                const float k = i / 8.f, j = 1 - k;
                por(j * j * ux + 2 * j * k * ax + k * k * bx, j * j * uy + 2 * j * k * ay + k * k * by);
            }
            ux = bx, uy = by;
        }
        fechar_contorno(false);
        if (ac == '\'') {
            por(m, -3.2f), por(m + 2, -5.2f);
        } else if (ac == '^') {
            por(m - 2.2f, -3.2f), por(m, -5.2f), por(m + 2.2f, -3.2f);
        } else if (ac == '~') {
            por(m - 3, -3.2f), por(m - 1.5f, -4.4f), por(m + 1.5f, -3.4f), por(m + 3, -4.6f);
        } else if (ac == ',') {
            por(m, 12), por(m + .8f, 14), por(m - 1, 15.4f);
        }
        fechar_contorno(false);
        px += (w + ENTRE_LETRAS) * e;
    }
    if (n_contornos_ > ini_caminho_) tracar(fechar_caminho(), altura * .15f, cor, alfa);
}

void Papel::encolhida(const desenho::Lista& l, Cor fundo_dela, float zoom) {
    limpar({0, 0, 0});
    disco(C, C, 207.f * zoom, fundo_dela);
    int n_cam = 0;  // a lista não diz quantos caminhos tem: vale o maior que as formas usam
    for (int i = 0; i < l.n_formas; i++) {
        if (l.formas[i].caminho >= n_cam) n_cam = l.formas[i].caminho + 1;
        for (int k = 0; k < l.formas[i].n_recortes; k++)
            if (l.formas[i].recortes[k] >= n_cam) n_cam = l.formas[i].recortes[k] + 1;
    }
    const int base = n_caminhos_;
    for (int i = 0; i < n_cam; i++) {
        for (int k = l.caminhos[i].contorno; k < l.caminhos[i].contorno + l.caminhos[i].n; k++) {
            const desenho::Contorno& c = l.contornos[k];
            for (int p = 0; p < c.n; p++) ponto(C + (c.pontos[p].x - C) * zoom, C + (c.pontos[p].y - C) * zoom);
            fechar_contorno(c.fechado);
        }
        fechar_caminho();
    }
    for (int i = 0; i < l.n_formas && !estourou_; i++) {
        if (n_formas_ >= MAX_FORMAS) {
            estourou_ = true;
            break;
        }
        desenho::Forma f = l.formas[i];
        f.caminho = uint16_t(f.caminho + base);
        f.largura *= zoom;
        for (int k = 0; k < f.n_recortes; k++) f.recortes[k] = int16_t(f.recortes[k] + base);
        formas_[n_formas_++] = f;
    }
    // o que passa do círculo (bochechas, olhos) some atrás de um anel preto
    if (zoom < 1) anel(C, C, 270.f * zoom, 127.f * zoom, {0, 0, 0});
}

void Papel::encolher(float zoom) {
    for (int i = 0; i < n_pontos_; i++)
        pontos_[i] = {C + (pontos_[i].x - C) * zoom, C + (pontos_[i].y - C) * zoom};
    for (int i = 0; i < n_formas_; i++) formas_[i].largura *= zoom;
    const Cor f = fundo_;
    fundo_ = {0, 0, 0};
    if (!(f.r | f.g | f.b)) return;
    disco(C, C, 207.f * zoom, f);  // o disco do fundo precisa ser a primeira forma
    if (estourou_) return;
    const desenho::Forma d = formas_[n_formas_ - 1];
    for (int i = n_formas_ - 1; i > 0; i--) formas_[i] = formas_[i - 1];
    formas_[0] = d;
}

float Papel::alcance() const {
    float m = 0;
    for (int i = 0; i < n_formas_; i++) {
        const desenho::Caminho& c = caminhos_[formas_[i].caminho];
        for (int k = c.contorno; k < c.contorno + c.n; k++)
            for (int p = 0; p < contornos_[k].n; p++) {
                const desenho::Ponto q = contornos_[k].pontos[p];
                const float d = std::hypot(q.x - C, q.y - C) + formas_[i].largura / 2;
                if (d > m) m = d;
            }
    }
    return m;
}

}  // namespace telas
