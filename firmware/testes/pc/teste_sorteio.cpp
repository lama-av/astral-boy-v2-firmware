// Teste dourado do sorteio no PC (etapa 6).
//  1. Para cada bichinho de dourado_sorteio.txt (1.003: os 3 de referência da Nebulosa e 1.000
//     DNAs, nos 7 arquétipos e 2 edições), faz o bichinho com nascer() e compara TUDO com o que
//     o editor calculou: eixos, personalidade, cores, bochechas, raridades, formas sorteadas,
//     variação dos efeitos e formas das poses. Portão: 100% iguais.
//  2. O bichinho padrão feito na placa é igual ao exportado na etapa 3 (bichinho_teste.h).
//  3. Leitura do código (AB-XXXX-XXXX-C, verificador).
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

#include "bichinho_teste.h"
#include "pacote_teste.h"
#include "sorteio.h"

namespace {

using nebulosa::Nascido;
const nebulosa::Pacote& P = pacote_teste::PACOTE;

int falhas = 0;
void confere(bool ok, const std::string& o_que, const std::string& detalhe = "") {
    std::printf("  %-6s %s%s%s\n", ok ? "OK" : "FALHOU", o_que.c_str(), detalhe.empty() ? "" : "  -> ", detalhe.c_str());
    if (!ok) falhas++;
}

std::string cor(const desenho::Cor& c) {
    char t[8];
    std::snprintf(t, sizeof(t), "%02x%02x%02x", c.r, c.g, c.b);
    return t;
}

// Compara um bichinho com a linha do editor. Devolve "" se igual, ou o primeiro campo diferente.
struct Leitor {
    std::istringstream in;
    std::string erro;
    explicit Leitor(const std::string& l) : in(l) {}
    std::string tok() {
        std::string t;
        in >> t;
        return t;
    }
    void texto(const char* campo, const std::string& tem) {
        const std::string e = tok();
        if (erro.empty() && e != tem) erro = std::string(campo) + ": editor " + e + ", placa " + tem;
    }
    void inteiro(const char* campo, int tem) { texto(campo, std::to_string(tem)); }
    void real(const char* campo, float tem) {  // o número do editor, como float, tem que ser o mesmo
        const std::string e = tok();
        if (erro.empty() && float(std::strtod(e.c_str(), nullptr)) != tem) {
            char t[64];
            std::snprintf(t, sizeof(t), "%.9g", tem);
            erro = std::string(campo) + ": editor " + e + ", placa " + t;
        }
    }
    void duplo(const char* campo, double tem) {  // personalidade: double igual
        const std::string e = tok();
        if (erro.empty() && std::strtod(e.c_str(), nullptr) != tem) {
            char t[64];
            std::snprintf(t, sizeof(t), "%.17g", tem);
            erro = std::string(campo) + ": editor " + e + ", placa " + t;
        }
    }
};

std::string compara(const std::string& linha, const Nascido& n, const char* nivel) {
    Leitor L(linha);
    const nebulosa::Bichinho& b = n.b;
    L.tok();  // hex
    L.tok();  // arquétipo
    L.tok();  // edição
    L.texto("nivel", nivel);
    for (int k = 0; k < nebulosa::N_EIXOS; k++) L.real("eixo", b.base[k]);
    L.real("fase", b.fase);
    for (int i = 0; i < P.n_tracos; i++) L.duplo(P.tracos[i].id, n.tracos[i]);
    L.texto("cor fundo", cor(b.fundo));
    L.texto("cor olho", cor(b.olho));
    L.texto("cor pupila", cor(b.pupila));
    L.texto("cor pupila2", b.tem_pupila2 ? cor(b.pupila2) : "-");
    L.texto("cor boca", cor(b.boca));
    L.texto("cor fav", cor(b.fav));
    L.inteiro("bochecha forma", b.bochecha.forma);
    L.real("bochecha tamanho", b.bochecha.tamanho);
    L.real("bochecha angulo", b.bochecha.angulo);
    L.real("bochecha fora", b.bochecha.fora);
    L.texto("bochecha cor", cor(b.bochecha.cor));
    L.texto("bochecha cor2", cor(b.bochecha.cor2));
    L.inteiro("ciclope", b.ciclope);
    L.inteiro("terceiro", b.terceiro);
    L.real("olho direito escala", b.olho_d_escala);
    L.real("olho direito redondo", b.olho_d_redondo);
    L.inteiro("forma da boca", b.forma_boca);
    for (int s = 0; s < nebulosa::N_SLOTS; s++) L.inteiro("lugar", b.slots[s]);
    L.inteiro("numero de formas", b.n_formas);
    for (int i = 0; i < b.n_formas && L.erro.empty(); i++) {
        L.texto("forma", n.ids[i]);
        const nebulosa::Forma& f = b.formas[i];
        L.inteiro("efeitos", f.n_fx);
        for (int j = 0; j < f.n_fx; j++) {
            const nebulosa::Fx& e = f.fx[j];
            L.inteiro("efeito tipo", e.tipo);
            L.real("efeito amp", e.amp);
            L.real("efeito freq", e.freq);
            L.real("efeito vel", e.vel);
            L.real("efeito escala", e.escala);
            L.real("efeito larg", e.larg);
            L.real("efeito passo", e.passo);
            L.real("efeito fps", e.fps);
            L.real("efeito desloc", e.desloc);
            L.real("efeito fase", e.fase);
        }
    }
    L.inteiro("numero de poses", b.n_poses);
    for (int i = 0; i < b.n_poses; i++)
        for (int s = 0; s < nebulosa::N_SLOTS; s++) L.inteiro(b.poses[i].id, b.poses[i].formas[s]);
    if (L.erro.empty() && !L.tok().empty()) L.erro = "sobrou coisa na linha do editor";
    return L.erro;
}

void teste_dourado(const std::string& aqui) {
    std::printf("\n[1] Teste dourado: placa x editor\n");
    std::ifstream f(aqui + "\\dourado_sorteio.txt");
    confere(bool(f), "abriu dourado_sorteio.txt");
    static Nascido n;
    std::string linha;
    int total = 0, iguais = 0, mostradas = 0;
    std::map<std::string, int> niveis;
    while (std::getline(f, linha)) {
        if (linha.empty() || linha[0] == '#') continue;
        total++;
        std::istringstream in(linha);
        std::string hex, arq, ed;
        in >> hex >> arq >> ed;
        const char* erro = nebulosa::nascer(P, hex.c_str(), nebulosa::achar_arquetipo(P, arq.c_str()),
                                            nebulosa::achar_edicao(ed.c_str()), n);
        std::string dif = erro ? std::string("nascer: ") + erro : compara(linha, n, nebulosa::nome_nivel(n.nivel));
        if (dif.empty()) {
            iguais++;
            niveis[nebulosa::nome_nivel(n.nivel)]++;
        } else if (mostradas++ < 8) {
            std::printf("      diferente: %s %s %s -> %s\n", hex.c_str(), arq.c_str(), ed.c_str(), dif.c_str());
        }
    }
    std::string nv;
    for (auto& [k, v] : niveis) nv += k + " " + std::to_string(v) + "  ";
    char t[160];
    std::snprintf(t, sizeof(t), "%d de %d iguais (%.1f%%)", iguais, total, total ? 100.0 * iguais / total : 0);
    confere(total >= 1000 && iguais == total, "1.000 DNAs 100% iguais ao editor", t);
    std::printf("         niveis: %s\n", nv.c_str());
}

void teste_padrao() {
    std::printf("\n[2] Bichinho padrao feito na placa x exportado na etapa 3\n");
    static Nascido n;
    const nebulosa::Bichinho& e = bichinho_teste::BICHINHO;
    const char* erro = nebulosa::nascer(P, e.codigo, nebulosa::achar_arquetipo(P, "equilibrado"), nebulosa::PETG, n);
    confere(!erro, "nasceu", erro ? erro : "");
    if (erro) return;
    const nebulosa::Bichinho& b = n.b;
    // o exportador da etapa 3 escreve os números com 7 algarismos: tolerância de 1 em 1 milhão
    auto perto = [](float a, float c) { return std::fabs(a - c) <= 1e-6f * std::fmax(1.f, std::fabs(c)); };
    bool ok = std::strcmp(b.codigo, e.codigo) == 0 && perto(b.fase, e.fase);
    for (int k = 0; k < nebulosa::N_EIXOS; k++) ok = ok && perto(b.base[k], e.base[k]);
    confere(ok, "codigo, rosto neutro e fase", b.codigo);
    ok = perto(b.pers.tempo, e.pers.tempo) && perto(b.pers.mola, e.pers.mola) && perto(b.pers.exag, e.pers.exag) &&
         perto(b.pers.restless, e.pers.restless) && perto(b.pers.blink, e.pers.blink);
    confere(ok, "personalidade");
    ok = cor(b.fundo) == cor(e.fundo) && cor(b.olho) == cor(e.olho) && cor(b.pupila) == cor(e.pupila) &&
         cor(b.pupila2) == cor(e.pupila2) && b.tem_pupila2 == e.tem_pupila2 && cor(b.boca) == cor(e.boca) &&
         cor(b.fav) == cor(e.fav) && cor(b.bochecha.cor) == cor(e.bochecha.cor) && cor(b.bochecha.cor2) == cor(e.bochecha.cor2);
    confere(ok, "cores");
    ok = b.bochecha.forma == e.bochecha.forma && perto(b.bochecha.tamanho, e.bochecha.tamanho) &&
         perto(b.bochecha.angulo, e.bochecha.angulo) && perto(b.bochecha.fora, e.bochecha.fora) && b.ciclope == e.ciclope &&
         b.terceiro == e.terceiro && perto(b.olho_d_escala, e.olho_d_escala) && perto(b.olho_d_redondo, e.olho_d_redondo) &&
         b.forma_boca == e.forma_boca;
    for (int s = 0; s < nebulosa::N_SLOTS; s++) ok = ok && b.slots[s] == e.slots[s];
    confere(ok, "bochechas, raridades, boca e lugares");
    ok = b.n_formas == e.n_formas;
    for (int i = 0; ok && i < b.n_formas; i++) {
        const nebulosa::Forma &x = b.formas[i], &y = e.formas[i];
        ok = std::memcmp(x.pts, y.pts, sizeof(x.pts)) == 0 && std::memcmp(x.pts_m, y.pts_m, sizeof(x.pts_m)) == 0 &&
             x.traco_estilo == y.traco_estilo && x.traco == y.traco && x.pupila == y.pupila && x.espelhar == y.espelhar &&
             x.gap == y.gap && x.n_fx == y.n_fx && x.repouso == y.repouso && x.repouso_amp == y.repouso_amp;
        for (int j = 0; ok && j < x.n_fx; j++) {
            const nebulosa::Fx &p = x.fx[j], &q = y.fx[j];
            ok = p.tipo == q.tipo && perto(p.amp, q.amp) && perto(p.freq, q.freq) && perto(p.vel, q.vel) &&
                 perto(p.escala, q.escala) && perto(p.larg, q.larg) && perto(p.passo, q.passo) && perto(p.fps, q.fps) &&
                 perto(p.desloc, q.desloc) && perto(p.fase, q.fase);
        }
    }
    confere(ok, "formas desenhadas (pontos iguais, efeitos com a mesma variacao)", std::to_string(b.n_formas) + " formas");
    ok = b.n_poses == e.n_poses;
    for (int i = 0; ok && i < b.n_poses; i++) {
        const nebulosa::Pose &x = b.poses[i], &y = e.poses[i];
        ok = std::strcmp(x.id, y.id) == 0 && std::memcmp(x.d, y.d, sizeof(x.d)) == 0 &&
             std::memcmp(x.extras, y.extras, sizeof(x.extras)) == 0 && std::memcmp(x.formas, y.formas, sizeof(x.formas)) == 0;
    }
    confere(ok, "poses", std::to_string(b.n_poses) + " poses");
}

void teste_codigo() {
    std::printf("\n[3] Codigo do bichinho\n");
    char hex[9];
    confere(nebulosa::ler_codigo("AB-3F9C-21E7-P", hex) && std::strcmp(hex, "3F9C21E7") == 0, "AB-3F9C-21E7-P");
    confere(nebulosa::ler_codigo("ab-3f9c-21e7-p", hex) && std::strcmp(hex, "3F9C21E7") == 0, "minusculas");
    confere(nebulosa::ler_codigo("3F9C21E7", hex), "so os 8 digitos");
    confere(nebulosa::ler_codigo("3F9C-21E7", hex), "8 digitos com traco");
    confere(!nebulosa::ler_codigo("AB-3F9C-21E7-Q", hex), "verificador errado: recusa");
    confere(!nebulosa::ler_codigo("AB-3F9C-21E", hex), "curto demais: recusa");
    confere(!nebulosa::ler_codigo("AB-3F9G-21E7", hex), "letra que nao e hexadecimal: recusa");
    confere(nebulosa::ler_codigo("ABA9481D", hex) && std::strcmp(hex, "ABA9481D") == 0, "DNA que comeca com AB (ABA9481D)");
    confere(nebulosa::ler_codigo("AB-ABA9-481D", hex) && std::strcmp(hex, "ABA9481D") == 0, "AB-ABA9-481D");
    static Nascido n;
    confere(nebulosa::nascer(P, "AB-3F9C-21E7-P", 99, 0, n) != nullptr, "arquetipo invalido: recusa");
    char t[64];
    std::snprintf(t, sizeof(t), "%zu bytes", sizeof(Nascido));
    confere(sizeof(Nascido) < 40 * 1024, "um bichinho nascido cabe em 40 KB", t);
}

}  // namespace

int main(int argc, char** argv) {
    const std::string aqui = argc > 1 ? argv[1] : ".";
    teste_dourado(aqui);
    teste_padrao();
    teste_codigo();
    std::printf("\nteste_sorteio: %s (%d falhas)\n", falhas ? "FALHOU" : "PASSOU", falhas);
    return falhas ? 1 : 0;
}
