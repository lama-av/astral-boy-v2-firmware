// Teste do bichinho no PC (etapa 3): o rosto em C++ (nebulosa/rosto.cpp) contra o editor.
//
// Para cada caso de casos_editor.h (cada pose parada e alguns instantes animados), monta o rosto
// com o código da placa e compara com:
//   1. o que o editor desenhou, redesenhado pelo mesmo desenhador da placa (casos_editor.h).
//      Os dois passam pelo mesmo desenhador, então qualquer diferença é erro da tradução do rosto
//      para C++. Portão apertado.
//   2. os pixels do navegador (saida/caso-N-240.rgb, gerados por ferramentas/bichinho/exportar.mjs).
//      Portão folgado, como o da etapa 2 (o navegador foge um pouco da conta exata nas bordas).
// Também confere: aplicar_pose igual ao applyPose do editor, desenho em faixas igual ao desenho
// da tela inteira, e o animador rodando 60 s por todas as poses sem estourar a cena.
// Salva em saida/: caso-N-comparar.png (navegador | editor redesenhado | placa |
// diferença modo exato x editor redesenhado, aumentada 8 vezes)
// e animacao.png (alguns quadros do animador).
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

#include "animador.h"
#include "bichinho_teste.h"
#include "casos_editor.h"
#include "comum.h"
#include "desenho.h"
#include "rosto.h"

namespace {

using namespace teste;
using nebulosa::N_EIXOS;
using nebulosa::N_SLOTS;

constexpr int FAIXA = 40;  // linhas por faixa, como na placa
constexpr double TRADUCAO_MIN_ATE4 = 99.8, TRADUCAO_MAX_MEDIA = 0.05;
constexpr double NAVEGADOR_MIN_ATE4 = 96.0, NAVEGADOR_MAX_MEDIA = 0.6;

const nebulosa::Bichinho& B = bichinho_teste::BICHINHO;

// Desenha a cena na tela inteira, de uma vez.
std::vector<uint8_t> desenhar_inteiro(const desenho::Lista& lista, desenho::Cor fundo) {
    std::vector<uint8_t> mem(desenho::Quadro::bytes_necessarios(TAM, TAM));
    desenho::Quadro q(TAM, TAM, mem.data());
    q.definir_escala(TAM / 412.f);
    q.limpar(fundo);
    desenho::desenhar_lista(q, lista);
    q.cantos_redondos();
    return std::vector<uint8_t>(q.rgb(), q.rgb() + size_t(TAM) * TAM * 3);
}

// Desenha em faixas de FAIXA linhas, como a placa.
std::vector<uint8_t> desenhar_em_faixas(const desenho::Lista& lista, desenho::Cor fundo) {
    static const desenho::Cantos cantos(TAM, TAM);
    std::vector<uint8_t> mem(desenho::Quadro::bytes_necessarios(TAM, FAIXA));
    std::vector<uint8_t> img(size_t(TAM) * TAM * 3);
    for (int y0 = 0; y0 < TAM; y0 += FAIXA) {
        const int h = TAM - y0 < FAIXA ? TAM - y0 : FAIXA;
        desenho::Quadro q(TAM, h, mem.data());
        q.definir_escala(TAM / 412.f);
        q.definir_faixa(y0, TAM);
        q.limpar(fundo);
        desenho::desenhar_lista(q, lista);
        q.cantos_redondos(cantos);  // pré-calculados, como na placa
        std::copy(q.rgb(), q.rgb() + size_t(TAM) * h * 3, img.begin() + size_t(y0) * TAM * 3);
    }
    return img;
}

bool testar_caso(int i, const CasoEditor& k, const std::string& pasta, double& ms_total) {
    const int ip = [&] {
        for (int p = 0; p < B.n_poses; p++)
            if (std::string(B.poses[p].id) == k.pose) return p;
        return -1;
    }();
    std::printf("caso %d: %s (t %.2f, piscada %.2f, respiro %.1f)\n", i, k.pose, k.t, k.piscada, k.respiro);
    if (ip < 0) {
        std::printf("  FALHOU  pose %s nao existe em bichinho_teste.h\n", k.pose);
        return false;
    }
    const nebulosa::Pose& pose = B.poses[ip];

    // estado do rosto, montado do mesmo jeito que o editor montou o caso
    static nebulosa::Morph morph[N_SLOTS];
    nebulosa::EstadoRosto e;
    nebulosa::aplicar_pose(B.base, pose.d, B.pers.exag, e.v);
    if (!std::isnan(k.olhar_x)) e.v[nebulosa::GAZE_X] = k.olhar_x;
    if (!std::isnan(k.olhar_y)) e.v[nebulosa::GAZE_Y] = k.olhar_y;
    float pior_v = 0;
    for (int a = 0; a < N_EIXOS; a++) pior_v = std::fmax(pior_v, std::fabs(e.v[a] - k.v_editor[a]));
    const float ex = B.pers.exag;
    if (k.tem_extras) {
        for (int a = 0; a < 5; a++) e.extras[a] = k.extras[a];
    } else {
        const float* d = pose.extras;
        e.extras[0] = d[0] * ex;
        e.extras[1] = d[1] * ex;
        e.extras[2] = std::fmax(.2f, 1 + d[2] * ex);
        e.extras[3] = d[3] * ex;
        e.extras[4] = std::fmax(0.f, 1 + d[4] * ex);
    }
    for (int a = 0; a < 5; a++) pior_v = std::fmax(pior_v, std::fabs(e.extras[a] - k.extras_editor[a]));
    e.t = k.t;
    e.piscada = k.piscada;
    e.respiro = k.respiro;
    for (int s = 0; s < N_SLOTS; s++) {
        const int id = pose.formas[s];
        if (id < 0) continue;
        nebulosa::Morph& m = morph[s];
        m.ativo = true;
        m.w = k.w[s];
        m.forma = &B.formas[id];
        for (int p = 0; p < nebulosa::PONTOS_FORMA; p++) {
            m.pts[p] = m.forma->pts[p];
            m.pts_m[p] = m.forma->pts_m[p];
        }
        e.morph[s] = &m;
    }
    const bool ok_v = pior_v < 1e-4f;
    std::printf("  %-6s eixos e rosto inteiro iguais ao editor (pior diferenca %.2g)\n", ok_v ? "OK" : "FALHOU", pior_v);

    // como a placa desenha (sem recortar as bochechas com o rosto no lugar)
    static nebulosa::Cena cena;
    auto t0 = std::chrono::steady_clock::now();
    nebulosa::montar_rosto(cena, B, e);
    std::vector<uint8_t> placa = desenhar_em_faixas(cena.lista(), cena.fundo);
    double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
    ms_total += ms;
    if (cena.estourou()) std::printf("  FALHOU  a cena estourou (pontos, contornos ou formas demais)\n");
    std::vector<uint8_t> inteiro = desenhar_inteiro(cena.lista(), cena.fundo);
    // modo exato (recorta as bochechas como o editor): é este que confere a tradução
    static nebulosa::Cena cena_exata;
    nebulosa::montar_rosto(cena_exata, B, e, true);
    std::vector<uint8_t> exata = desenhar_em_faixas(cena_exata.lista(), cena_exata.fundo);
    std::vector<uint8_t> editor = desenhar_inteiro(*k.lista, {0, 0, 0});
    std::vector<uint8_t> nav = ler(pasta + "/saida/caso-" + std::to_string(i) + "-240.rgb");

    Comparacao c_faixas = comparar(placa.data(), inteiro.data());
    Comparacao c_trad = comparar(exata.data(), editor.data());
    Comparacao c_atalho = comparar(placa.data(), exata.data());
    const bool ok_faixas = c_faixas.pior <= 1;
    const bool ok_trad = c_trad.ate4 >= TRADUCAO_MIN_ATE4 && c_trad.media <= TRADUCAO_MAX_MEDIA;
    mostrar("faixas x tela inteira", c_faixas, ok_faixas);
    mostrar("modo exato x editor redesenhado", c_trad, ok_trad);
    std::printf("  (info)  placa x modo exato (so a borda)  iguais (ate 4): %6.2f%%  media: %.3f  pior: %3d\n",
                c_atalho.ate4, c_atalho.media, c_atalho.pior);
    bool ok_nav = true;
    if (nav.size() == size_t(TAM) * TAM * 3) {
        Comparacao c_nav = comparar(placa.data(), nav.data());
        ok_nav = c_nav.ate4 >= NAVEGADOR_MIN_ATE4 && c_nav.media <= NAVEGADOR_MAX_MEDIA;
        mostrar("placa x navegador", c_nav, ok_nav);
    } else {
        nav.assign(size_t(TAM) * TAM * 3, 0);
        std::printf("  (sem saida/caso-%d-240.rgb: rode ferramentas/bichinho/exportar.mjs para comparar com o navegador)\n", i);
    }
    std::printf("  %d pontos na cena; montar + desenhar no PC: %.2f ms\n", cena.n_pontos(), ms);

    std::vector<uint8_t> lado(size_t(TAM) * 4 * TAM * 3);
    for (int y = 0; y < TAM; y++) {
        for (int x = 0; x < TAM; x++) {
            size_t p = (size_t(y) * TAM + x) * 3;
            uint8_t* l = lado.data() + (size_t(y) * TAM * 4 + x) * 3;
            for (int c = 0; c < 3; c++) {
                l[c] = nav[p + c];
                l[TAM * 3 + c] = editor[p + c];
                l[TAM * 6 + c] = placa[p + c];
                int d8 = std::abs(int(exata[p + c]) - int(editor[p + c])) * 8;
                l[TAM * 9 + c] = uint8_t(d8 > 255 ? 255 : d8);
            }
        }
    }
    salvar_png(pasta + "/saida/caso-" + std::to_string(i) + "-comparar.png", lado.data(), TAM * 4, TAM);
    return ok_v && ok_faixas && ok_trad && ok_nav && !cena.estourou();
}

// O animador roda 60 s a 30 quadros por segundo, trocando de pose a cada 2 s.
bool testar_animador(const std::string& pasta) {
    std::printf("animador: 60 s a 30 quadros por segundo, trocando de pose a cada 2 s\n");
    static nebulosa::Animador anim(B, 1234);
    static nebulosa::Cena cena;
    bool ok = true;
    int max_pontos = 0;
    bool nan = false;
    constexpr int COLUNAS = 6, N_PRINTS = 12;
    std::vector<uint8_t> tira(size_t(TAM) * COLUNAS * TAM * (N_PRINTS / COLUNAS) * 3);
    int prints = 0;
    for (int q = 0; q < 30 * 60; q++) {
        if (q % 60 == 0) anim.escolher_pose((q / 60) % B.n_poses);
        anim.passo(1.f / 30);
        anim.montar(cena);
        if (cena.estourou()) ok = false;
        max_pontos = cena.n_pontos() > max_pontos ? cena.n_pontos() : max_pontos;
        const desenho::Lista L = cena.lista();
        for (int f = 0; f < L.n_formas; f++) {  // nenhum ponto pode virar NaN ou infinito
            const desenho::Caminho& cam = L.caminhos[L.formas[f].caminho];
            for (int c = cam.contorno; c < cam.contorno + cam.n; c++)
                for (int p = 0; p < L.contornos[c].n; p++)
                    if (!std::isfinite(L.contornos[c].pontos[p].x) || !std::isfinite(L.contornos[c].pontos[p].y)) {
                        if (!nan) std::printf("  FALHOU  ponto invalido no quadro %d\n", q);
                        nan = true;
                    }
        }
        if (q % 150 == 75 && prints < N_PRINTS) {  // um print no meio de cada pose
            std::vector<uint8_t> img = desenhar_em_faixas(L, cena.fundo);
            const int cx = prints % COLUNAS, cy = prints / COLUNAS;
            for (int y = 0; y < TAM; y++)
                std::copy(img.begin() + size_t(y) * TAM * 3, img.begin() + size_t(y + 1) * TAM * 3,
                          tira.begin() + ((size_t(cy) * TAM + y) * TAM * COLUNAS + size_t(cx) * TAM) * 3);
            prints++;
        }
    }
    salvar_png(pasta + "/saida/animacao.png", tira.data(), TAM * COLUNAS, TAM * (N_PRINTS / COLUNAS));
    std::printf("  %-6s sem estourar a cena (no maximo %d pontos de %d)\n", ok ? "OK" : "FALHOU", max_pontos,
                nebulosa::Cena::MAX_PONTOS);
    return ok && !nan;
}

}  // namespace

int main(int argc, char** argv) {
    preparar_crc();
    std::string pasta = argc > 1 ? argv[1] : ".";
    bool passou = true;
    double ms = 0;
    for (int i = 0; i < N_CASOS; i++) passou = testar_caso(i, CASOS[i], pasta, ms) && passou;
    std::printf("media para montar e desenhar um rosto no PC: %.2f ms\n", ms / N_CASOS);
    passou = testar_animador(pasta) && passou;
    std::printf("RESULTADO: %s\n", passou ? "PASSOU" : "FALHOU");
    return passou ? 0 : 1;
}
