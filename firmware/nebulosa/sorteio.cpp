// Sorteio G1: ver sorteio.h. Cada conta está escrita na mesma ordem do editor (a ordem muda o
// arredondamento do double); o nome da função do editor está ao lado.
#include "sorteio.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace nebulosa {

namespace {

constexpr double PI_D = 3.141592653589793;

// ---- constantes do G1 (no editor ficam no código, não na espécie) ----

// COLOR_GENES
constexpr const char* GENES_COR[] = {
    "hue", "bgL", "eyeHue", "eyeS", "eyeL", "pupilL", "favMode", "favShift", "vivid1", "vivid2", "difScale",
    "difShape", "cheekHue", "contA", "contF", "cheekCol", "cheekS", "cheekL", "light", "cheekDiff", "cheekCol2",
    "cheekHue2", "ccCol", "ccHue", "ccCol2", "ccHue2", "ccDiff", "ccSize", "ccS", "ccL", "autO", "autOp", "autB",
    "autBp", "autP", "autPp", "autC", "autCp"};
constexpr int N_COR = sizeof(GENES_COR) / sizeof(GENES_COR[0]);
enum : int { C_HUE, C_BGL, C_EYEHUE, C_EYES, C_EYEL, C_PUPILL, C_FAVMODE, C_FAVSHIFT, C_VIVID1, C_VIVID2,
             C_DIFSCALE, C_DIFSHAPE, C_CHEEKHUE, C_CONTA, C_CONTF, C_CHEEKCOL, C_CHEEKS, C_CHEEKL, C_LIGHT,
             C_CHEEKDIFF, C_CHEEKCOL2, C_CHEEKHUE2 };

// CT: tipos de contorno do olho
struct Contorno {
    double a[2], f[2], s;
    bool drop;
};
constexpr Contorno CT[] = {{{0, 0}, {8, 8}, 0, false},         {{.04, .08}, {6, 10}, 0, false},
                           {{.06, .11}, {9, 15}, .9, false},   {{.08, .13}, {4, 6}, 0, false},
                           {{.025, .045}, {18, 26}, .9, false}, {{.12, .17}, {1, 1}, .45, true}};

// CHEEK_CORES (h < 0 = cor favorita)
struct CorBochecha {
    double h, w, ch[N_EDICOES];
};
constexpr CorBochecha CORES_BOCHECHA[] = {{318, 36, {55, 45}}, {-1, 20, {20, 25}}, {16, 24, {15, 15}}, {282, 30, {10, 15}}};
constexpr int N_CORES_BOCHECHA = 4;

constexpr const char* NIVEIS[N_NIVEIS] = {"comum", "incomum", "raro", "epico", "lendario"};
constexpr const char* EDICOES[N_EDICOES] = {"petg", "resina"};
constexpr const char* B32 = "0123456789ABCDEFGHJKMNPQRSTVWXYZ";
constexpr const char* FX_PARAMS[6] = {"amp", "freq", "vel", "escala", "larg", "passo"};

// ---- contas do JavaScript ----

double js_round(double x) { return std::floor(x + .5); }  // Math.round
double clamp(double x, double a, double b) { return std::fmin(b, std::fmax(a, x)); }

// toFixed(2) para número >= 0: arredonda a expansão decimal exata, empate para cima.
double to_fixed2(double v) {
    char s[64];
    std::snprintf(s, sizeof(s), "%.25f", v);
    char* p = std::strchr(s, '.');
    if (!p) return v;
    long inteiro = std::strtol(s, nullptr, 10);
    const int d1 = p[1] - '0', d2 = p[2] - '0', d3 = p[3] - '0';
    long cent = inteiro * 100 + d1 * 10 + d2;
    if (d3 >= 5) cent++;
    char t[32];
    std::snprintf(t, sizeof(t), "%ld.%02ld", cent / 100, cent % 100);
    return std::strtod(t, nullptr);  // o double mais perto do texto, como +"0.35" no JS
}

// mulberry
struct Mulberry {
    uint32_t a;
    double operator()() {
        a += 0x6D2B79F5u;
        uint32_t t = a;
        t = (t ^ (t >> 15)) * (t | 1u);
        t ^= t + (t ^ (t >> 7)) * (t | 61u);
        return double(t ^ (t >> 14)) / 4294967296.0;
    }
};

Mulberry gene_rng(const char* hex, const char* prefixo, const char* nome) {  // geneRng
    char s[96];
    std::snprintf(s, sizeof(s), "%s|%s%s", hex, prefixo, nome);
    return Mulberry{hash32(s)};
}
int byte_sino(Mulberry r) {  // bellByte
    const double a = r(), b = r(), c = r();
    const double v = std::floor((a + b + c) / 3 * 256);
    return int(v < 255 ? v : 255);
}
int byte_uni(Mulberry r) { return int(std::floor(r() * 256)); }  // uniByte

int pick_cat(double b, const double* ch, int n) {  // pickCat
    double tot = 0;
    for (int i = 0; i < n; i++) tot = tot + ch[i];
    if (tot == 0) tot = 1;
    const double x = b / 256 * tot;
    double acc = 0;
    for (int i = 0; i < n; i++) {
        acc += ch[i];
        if (x < acc) return i;
    }
    return n - 1;
}

desenho::Cor hsl(double h, double s, double l) {  // hsl2hex
    h = std::fmod(std::fmod(h, 360) + 360, 360);
    s = clamp(s, 0, 1);
    l = clamp(l, 0, 1);
    const double a = s * std::fmin(l, 1 - l);
    auto f = [&](double n) {
        const double k = std::fmod(n + h / 30, 12);
        return l - a * std::fmax(-1, std::fmin(std::fmin(k - 3, 9 - k), 1));
    };
    return {uint8_t(js_round(f(0) * 255)), uint8_t(js_round(f(8) * 255)), uint8_t(js_round(f(4) * 255))};
}

int achar(const char* id, const char* const* lista, int n) {
    for (int i = 0; i < n; i++)
        if (std::strcmp(lista[i], id) == 0) return i;
    return -1;
}

struct Genoma {  // genome()
    int f[32], p[MAX_TRACOS], c[N_COR], r[16];
};

}  // namespace

// ---- públicas ----

const char* nome_nivel(int nivel) { return nivel >= 0 && nivel < N_NIVEIS ? NIVEIS[nivel] : "?"; }
const char* nome_edicao(int edicao) { return edicao >= 0 && edicao < N_EDICOES ? EDICOES[edicao] : "?"; }

uint32_t hash32(const char* s) {  // hash32 (FNV-1a sobre os códigos dos caracteres; os ids são ASCII)
    uint32_t h = 0x811c9dc5u;
    for (; *s; s++) {
        h ^= uint8_t(*s);
        h *= 0x01000193u;
    }
    return h;
}

char verificador(const char* hex8) {  // checkChar
    int s = 0;
    for (int i = 0; i < 8; i++) {
        const char ch = hex8[i];
        const int v = ch <= '9' ? ch - '0' : ch - 'A' + 10;
        s += v * (i + 1);
    }
    return B32[s % 32];
}

namespace {
// XXXX-?XXXX(-?C)? ; true se o texto inteiro casar
bool ler_digitos(const char* s, char hex[9]) {
    int k = 0;
    for (int bloco = 0; bloco < 2; bloco++) {
        for (int i = 0; i < 4; i++, s++) {
            const char ch = *s;
            if (!((ch >= '0' && ch <= '9') || (ch >= 'A' && ch <= 'F'))) return false;
            hex[k++] = ch;
        }
        if (bloco == 0 && *s == '-') s++;
    }
    hex[8] = 0;
    if (*s == '-') s++;
    if (*s) {  // verificador
        const bool letra = (*s >= '0' && *s <= '9') || (*s >= 'A' && *s <= 'Z');
        if (!letra || s[1] != 0 || *s != verificador(hex)) return false;
    }
    return true;
}
}  // namespace

bool ler_codigo(const char* texto, char hex[9]) {  // parseInput (sem o MAC)
    char t[32];
    int n = 0;
    for (const char* c = texto; *c && n < 31; c++) {
        char ch = *c;
        if (ch >= 'a' && ch <= 'z') ch = char(ch - 32);
        if (ch == ' ' || ch == '\t') continue;
        t[n++] = ch;
    }
    t[n] = 0;
    // como a expressão do editor: tenta com o "AB" na frente e, se não casar, sem ele (o DNA
    // também pode começar com AB, como ABA9481D)
    if (t[0] == 'A' && t[1] == 'B') {
        if (ler_digitos(t + 2 + (t[2] == '-'), hex)) return true;
    }
    return ler_digitos(t, hex);
}

int achar_arquetipo(const Pacote& p, const char* id) {
    for (int i = 0; i < p.n_arquetipos; i++)
        if (std::strcmp(p.arquetipos[i].id, id) == 0) return i;
    return -1;
}

int achar_edicao(const char* id) { return achar(id, EDICOES, N_EDICOES); }

const char* nascer(const Pacote& P, const char* codigo, int arq, int ed, Nascido& n) {
    char hex[9];
    if (!ler_codigo(codigo, hex)) return "codigo invalido (use AB-XXXX-XXXX-C)";
    if (arq < 0 || arq >= P.n_arquetipos) return "arquetipo invalido";
    if (ed < 0 || ed >= N_EDICOES) return "edicao invalida (petg ou resina)";
    if (P.n_genes > 32 || P.n_tracos > MAX_TRACOS || P.n_raridades > 16 || P.n_poses > MAX_POSES)
        return "pacote grande demais para o firmware";
    const double luck = 1;  // LUCK do editor: o toy usa sempre 1

    // genome()
    Genoma g;
    for (int i = 0; i < P.n_genes; i++) {
        const Mulberry r = gene_rng(hex, "f.", P.genes[i].id);
        g.f[i] = P.genes[i].sino ? byte_sino(r) : byte_uni(r);
    }
    for (int i = 0; i < P.n_tracos; i++) g.p[i] = byte_sino(gene_rng(hex, "p.", P.tracos[i].id));
    for (int i = 0; i < N_COR; i++) {
        const Mulberry r = gene_rng(hex, "c.", GENES_COR[i]);
        g.c[i] = i == C_HUE ? byte_sino(r) : byte_uni(r);
    }
    for (int i = 0; i < P.n_raridades; i++) g.r[i] = byte_uni(gene_rng(hex, "r.", P.raridades[i].id));

    // phenotype(): raridades
    auto rara = [&](const char* id) {
        for (int i = 0; i < P.n_raridades; i++)
            if (std::strcmp(P.raridades[i].id, id) == 0) {
                const double lim = std::fmin(95, P.raridades[i].pct[ed] * luck);
                return g.r[i] / 256.0 * 100 < lim;
            }
        return false;
    };
    const bool r_ciclope = rara("ciclope");
    const bool r_olhos = rara("olhos"), r_hetero = rara("hetero") && !r_ciclope, r_nariz = rara("nariz"),
               r_contra = rara("contra"), r_invert = rara("invert"), r_dif = rara("dif") && !r_ciclope,
               r_terceiro = rara("terceiro");

    // genes de forma
    auto slot_do_gene = [](const char* id) {
        if (!std::strcmp(id, "eyeShape")) return int(SLOT_OLHO);
        if (!std::strcmp(id, "pupilShape")) return int(SLOT_PUPILA);
        if (!std::strcmp(id, "mouthShape")) return int(SLOT_BOCA);
        if (!std::strcmp(id, "cheekShape")) return int(SLOT_BOCHECHA);
        return -1;
    };
    double F[32];
    int sorteada[N_SLOTS] = {-1, -1, -1, -1};  // forma do pacote sorteada em cada lugar (drawn)
    struct Escolha {
        int gene, nivel;
    } escolhas[32];
    int n_escolhas = 0;
    for (int i = 0; i < P.n_genes; i++) {
        const GeneForma& f = P.genes[i];
        const int b = g.f[i];
        if (f.sino) {
            F[i] = f.min + b / 255.0 * (f.max - f.min);
            continue;
        }
        // genePool()
        struct Item {
            int i, forma, nivel;
        } pool[MAX_OPCOES + 64];
        double w[MAX_OPCOES + 64];
        int np = 0;
        for (int k = 0; k < f.n; k++)
            if (f.ativo[k]) pool[np++] = {k, -1, f.nivel[k]};
        const int slot = slot_do_gene(f.id);
        if (slot >= 0)
            for (int k = 0; k < P.n_formas && np < MAX_OPCOES + 64; k++)
                if (P.formas[k].slot == slot && P.formas[k].geracao) pool[np++] = {-1, k, P.formas[k].nivel};
        int ci = -1;
        for (int k = 0; k < f.n; k++)
            if (f.nivel[k] == COMUM) {
                ci = k;
                break;
            }
        if (np == 0) pool[np++] = {ci > 0 ? ci : 0, -1, COMUM};
        const bool pupila = !std::strcmp(f.id, "pupilShape");
        for (int k = 0; k < np; k++)
            w[k] = P.pesos[pool[k].nivel][ed] * (pool[k].nivel == COMUM ? 1 : luck) *
                   (pupila && r_olhos && pool[k].nivel != COMUM ? 3 : 1);
        const Item& pk = pool[pick_cat(b, w, np)];
        const int bi = pk.i >= 0 ? pk.i : (ci > 0 ? ci : 0);
        F[i] = f.valores[bi];
        if (pk.forma >= 0) sorteada[slot] = pk.forma;
        escolhas[n_escolhas++] = {i, pk.nivel};
    }
    auto gene = [&](const char* id) {
        for (int i = 0; i < P.n_genes; i++)
            if (!std::strcmp(P.genes[i].id, id)) return i;
        return -1;
    };
    auto Fv = [&](const char* id) {
        const int i = gene(id);
        return i >= 0 ? F[i] : 0.0;
    };
    const int i_contour = gene("contour");
    if (sorteada[SLOT_OLHO] >= 0 && i_contour >= 0) F[i_contour] = 0;

    // personalidade
    double Pv[MAX_TRACOS];
    const Arquetipo& A = P.arquetipos[arq];
    for (int i = 0; i < P.n_tracos; i++) {
        const Traco& t = P.tracos[i];
        const double R = t.max - t.min;
        const double dev = clamp((g.p[i] / 255.0 - .5) * (P.desvio / 0.1667) * R, -P.corte * R, P.corte * R);
        const double v = clamp(A.p[i] + dev, t.min, t.max);
        Pv[i] = !std::strcmp(t.id, "delay") ? js_round(v / 10) * 10 : to_fixed2(v);
    }
    auto traco = [&](const char* id) {
        for (int i = 0; i < P.n_tracos; i++)
            if (!std::strcmp(P.tracos[i].id, id)) return i;
        return -1;
    };
    auto pers = [&](const char* id) {
        const int i = traco(id);
        return i >= 0 ? Pv[i] : 0.0;
    };

    // rosto neutro (base)
    int ct = int(Fv("contour"));
    if (ct < 0 || ct > 5) ct = 0;
    const Contorno& C = CT[ct];
    auto lerp = [](const double* r, int b) { return r[0] + (r[1] - r[0]) * b / 255; };
    double base[N_EIXOS];
    base[EYE_W] = Fv("eyeSize");
    base[EYE_H] = Fv("eyeSize") * Fv("eyeAspect");
    base[EYE_GAP] = Fv("eyeGap");
    base[EYE_Y] = Fv("eyeY");
    base[EYE_ROUND] = Fv("eyeShape");
    base[EYE_TILT] = Fv("eyeTilt");
    base[OPEN] = 1;
    base[HAPPY] = 0;
    base[AMP] = lerp(C.a, g.c[C_CONTA]);
    base[FREQ] = js_round(lerp(C.f, g.c[C_CONTF]));
    base[SPIKE] = C.s;
    base[FLOW] = C.drop ? 0 : .4 + pers("restless") * 2;
    const double fase = C.drop ? PI_D : 0;
    base[BLUSH] = .5;
    base[PUPIL] = Fv("pupilSize");
    base[SLIT] = Fv("pupilShape");
    base[GAZE_X] = 0;
    base[GAZE_Y] = 0;
    base[MOUTH_W] = Fv("mouthSize");
    base[MOUTH_OPEN] = Fv("mouthOpen");
    base[MOUTH_SMILE] = Fv("mouthSmile");
    base[MOUTH_Y] = Fv("mouthY");
    base[THIRD] = 0;

    // cores
    auto pn = [&](const char* id) {
        const int i = traco(id);
        return i >= 0 ? (Pv[i] - P.tracos[i].min) / (P.tracos[i].max - P.tracos[i].min) : 0.0;
    };
    double energia = (pn("tempo") + pn("restless") + pn("mola")) / 3;
    if (r_contra) energia = 1 - energia;
    const double sat = .25 + .6 * energia, hue = A.hue + (g.c[C_HUE] / 255.0 - .5) * 70;
    const double fav = hue + (g.c[C_FAVMODE] < 128 ? 0 : 150 + g.c[C_FAVSHIFT] / 255.0 * 60);
    const bool claro = (g.c[C_LIGHT] / 256.0 * 100 < P.fundo_claro[ed]) != r_invert;
    desenho::Cor bg, eye, pupil, mouth, cfav, pupil2{0, 0, 0};
    if (claro) {
        bg = hsl(hue, .1 + .25 * g.c[C_EYES] / 255, .93 + .05 * g.c[C_BGL] / 255);
        eye = hsl(hue + g.c[C_EYEHUE] / 255.0 * 60, .25, .08 + .07 * g.c[C_EYEL] / 255);
        pupil = hsl(hue, .3, .28 + .08 * g.c[C_PUPILL] / 255);
        mouth = hsl(fav, clamp(sat + .2, 0, 1), .5);
        cfav = hsl(fav, clamp(sat + .1, 0, 1), .55);
    } else {
        bg = hsl(hue, .2 + .3 * sat, .04 + g.c[C_BGL] / 255.0 * .08);
        eye = hsl(hue + g.c[C_EYEHUE] / 255.0 * 180, .08 + .35 * g.c[C_EYES] / 255, .88 + .09 * g.c[C_EYEL] / 255);
        pupil = hsl(hue, .2 + .25 * sat, .06 + .08 * g.c[C_PUPILL] / 255);
        mouth = hsl(fav, sat, .76 - .16 * energia);
        cfav = hsl(fav, clamp(sat + .1, 0, 1), .6);
    }
    if (r_olhos) pupil = hsl(g.c[C_VIVID1] / 256.0 * 360, .82, .55);
    if (r_hetero) pupil2 = hsl(g.c[C_VIVID2] / 256.0 * 360, .82, .55);
    const double olho_escala = r_dif ? .72 + g.c[C_DIFSCALE] / 255.0 * .12 : 1;
    const double olho_redondo = r_dif ? (g.c[C_DIFSHAPE] < 128 ? 4.5 : 2) : -1;

    // nível (tier)
    const int rc = int(r_olhos) + int(r_hetero) + int(r_nariz) + int(r_contra) + int(r_invert);
    int smax = 0, sraros = 0;
    for (int k = 0; k < n_escolhas; k++) {
        if (escolhas[k].gene == i_contour && sorteada[SLOT_OLHO] >= 0) continue;
        if (escolhas[k].nivel > smax) smax = escolhas[k].nivel;
        if (escolhas[k].nivel == RARO) sraros++;
    }
    const int tr = rc + sraros;
    const int nivel = (r_terceiro || smax >= 4)                    ? LENDARIO
                      : (r_dif || r_ciclope || smax >= 3 || tr >= 2) ? EPICO
                      : tr == 1                                       ? RARO
                      : smax >= 1                                     ? INCOMUM
                                                                      : COMUM;

    // bochechas
    double chs[N_CORES_BOCHECHA];
    for (int k = 0; k < N_CORES_BOCHECHA; k++) chs[k] = CORES_BOCHECHA[k].ch[ed == PETG ? 0 : 1];
    const int ci = pick_cat(g.c[C_CHEEKCOL], chs, N_CORES_BOCHECHA);
    const CorBochecha& C2 = CORES_BOCHECHA[ci];
    const double h1 = C2.h < 0 ? fav : C2.h + (g.c[C_CHEEKHUE] / 255.0 - .5) * C2.w;
    const double bs = .65 + .25 * g.c[C_CHEEKS] / 255, bl = .56 + .14 * g.c[C_CHEEKL] / 255;
    const desenho::Cor bcor = hsl(h1, bs, bl);
    desenho::Cor bcor2 = bcor;
    if (g.c[C_CHEEKDIFF] / 256.0 * 100 < P.bochechas_dif[ed]) {
        const int cj = pick_cat(g.c[C_CHEEKCOL2], chs, N_CORES_BOCHECHA);
        const CorBochecha& C3 = CORES_BOCHECHA[cj];
        double h2 = C3.h < 0 ? fav : C3.h + (g.c[C_CHEEKHUE2] / 255.0 - .5) * C3.w;
        if (cj == ci) h2 += 28 + g.c[C_CHEEKHUE2] / 255.0 * 20;
        bcor2 = hsl(h2, bs, bl);
    }

    // semente da variação dos efeitos (fxSeed)
    char semente[16], lista[64];
    std::snprintf(lista, sizeof(lista), "%d,%d,%d,%d,%d", g.f[gene("eyeSize")], g.p[traco("tempo")], g.c[C_HUE],
                  g.c[C_BGL], g.f[gene("mouthSize")]);
    std::snprintf(semente, sizeof(semente), "%u", unsigned(hash32(lista)));

    // ---- monta o Bichinho, na ordem de exportarToy ----
    std::memset(&n, 0, sizeof(Nascido));
    n.arquetipo = arq;
    n.edicao = ed;
    n.nivel = nivel;
    for (int i = 0; i < P.n_tracos; i++) n.tracos[i] = Pv[i];
    std::snprintf(n.codigo, sizeof(n.codigo), "AB-%.4s-%.4s-%c", hex, hex + 4, verificador(hex));

    int n_formas = 0;
    bool estourou = false;
    auto idx = [&](int k) -> int8_t {  // idx() de exportarToy: forma do pacote -> forma do bichinho
        if (k < 0 || !P.formas[k].tem_pontos) return -1;
        for (int i = 0; i < n_formas; i++)
            if (n.ids[i] == P.formas[k].id) return int8_t(i);
        if (n_formas >= MAX_FORMAS_BICHO) {
            estourou = true;
            return -1;
        }
        const FormaPacote& S = P.formas[k];
        Forma& o = n.formas[n_formas];
        std::memcpy(o.pts, S.pts, sizeof(o.pts));
        std::memcpy(o.pts_m, S.pts_m, sizeof(o.pts_m));
        o.traco_estilo = S.traco_estilo;
        o.traco = S.traco;
        o.pupila = S.pupila;
        o.espelhar = S.espelhar;
        o.gap = S.gap;
        o.repouso = S.repouso;
        o.repouso_amp = S.repouso_amp;
        o.n_fx = S.n_fx;
        for (int j = 0; j < S.n_fx; j++) {  // fxVarFor() + a aplicação em exportarToy
            const FxPacote& e = S.fx[j];
            double v[6] = {e.amp, e.freq, e.vel, e.escala, e.larg, e.passo};
            for (int q = 0; q < 6; q++) {
                if (!(e.tem & (1 << q))) continue;
                char s[160];
                std::snprintf(s, sizeof(s), "%s|fx|%s|%d|%s", semente, S.id, e.j, FX_PARAMS[q]);
                const double m = 1 + (Mulberry{hash32(s)}() * 2 - 1) * e.var;
                v[q] = q == 1 ? std::fmax(1, js_round(v[q] * m)) : v[q] * m;
            }
            char s[160];
            std::snprintf(s, sizeof(s), "%s|fx|%s|%d|fase", semente, S.id, e.j);
            const double ph = Mulberry{hash32(s)}() * 20;
            o.fx[j] = {e.tipo, float(v[0]), float(v[1]), float(v[2]), float(v[3]), float(v[4]), float(v[5]), float(e.fps),
                       float(e.desloc), float(ph)};
        }
        n.ids[n_formas] = S.id;
        return int8_t(n_formas++);
    };

    Bichinho& b = n.b;
    b.codigo = n.codigo;
    for (int k = 0; k < N_EIXOS; k++) b.base[k] = float(base[k]);
    b.fase = float(fase);
    b.pers = {float(pers("tempo")), float(pers("mola")), float(pers("exag")), float(pers("restless")), float(pers("blink"))};
    b.fundo = bg;
    b.olho = eye;
    b.pupila = pupil;
    b.tem_pupila2 = r_hetero;
    b.pupila2 = r_hetero ? pupil2 : pupil;
    b.boca = mouth;
    b.fav = cfav;
    b.bochecha = {int(Fv("cheekShape")), float(Fv("cheekSize")), float(Fv("cheekAngle")), float(Fv("cheekOut")), bcor, bcor2};
    b.ciclope = r_ciclope;
    b.terceiro = r_terceiro;
    b.olho_d_escala = float(olho_escala);
    b.olho_d_redondo = float(olho_redondo);
    b.forma_boca = int(Fv("mouthShape"));
    for (int sl = 0; sl < N_SLOTS; sl++) b.slots[sl] = idx(sorteada[sl]);
    for (int i = 0; i < P.n_poses; i++) {
        const PosePacote& q = P.poses[i];
        Pose& o = n.poses[i];
        o.id = q.id;
        o.nome = q.nome;
        std::memcpy(o.d, q.d, sizeof(o.d));
        std::memcpy(o.extras, q.extras, sizeof(o.extras));
        for (int sl = 0; sl < N_SLOTS; sl++)
            o.formas[sl] = q.formas[sl] == -2 ? int8_t(-1) : idx(q.formas[sl] >= 0 ? q.formas[sl] : sorteada[sl]);
    }
    if (estourou) return "formas demais para o firmware (MAX_FORMAS_BICHO)";
    b.formas = n.formas;
    b.n_formas = n_formas;
    b.poses = n.poses;
    b.n_poses = P.n_poses;
    return nullptr;
}

}  // namespace nebulosa
