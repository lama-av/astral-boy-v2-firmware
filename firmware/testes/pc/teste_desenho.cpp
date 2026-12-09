// Teste do desenhador no PC: desenha o rosto padrão e a cartela com o mesmo código da placa
// e compara pixel a pixel com o que o navegador (editor Nebulosa) desenhou.
// Também compara com a conta exata (referencia_exata.h), que diz se o desenhador está certo.
// Rodar com rodar.ps1. Salva em saida/: <cena>-placa.png e <cena>-comparar.png
// (editor | conta exata | desenhador da placa | diferença placa x exata aumentada 8 vezes).
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

#include "cartela.h"
#include "comum.h"
#include "desenho.h"
#include "referencia_exata.h"
#include "rosto_teste.h"

namespace {

using namespace teste;

// Portões. Contra a conta exata: apertado (o desenhador tem que estar certo). Sobram poucos
// pixels diferentes por duas aproximações conhecidas, as mesmas dos navegadores: canto agudo de
// traço (a cobertura supõe borda reta dentro do pixel) e pixel onde a borda da forma cruza a borda
// do recorte (as coberturas são multiplicadas, não intersectadas).
// Contra o editor: mais folgado, porque o próprio navegador foge da conta exata nas bordas
// (recorte encolhido em quase meio pixel, traços de polígono diferentes dos de arco).
constexpr double EXATO_MIN_ATE4 = 99.0, EXATO_MAX_MEDIA = 0.15;
constexpr double EDITOR_MIN_ATE4 = 96.0, EDITOR_MAX_MEDIA = 0.6;

bool testar(const char* nome, const desenho::Lista& lista, const std::string& pasta) {
    std::printf("%s\n", nome);
    std::vector<uint8_t> memoria(desenho::Quadro::bytes_necessarios(TAM, TAM));
    desenho::Quadro q(TAM, TAM, memoria.data());
    q.definir_escala(TAM / 412.f);
    auto t0 = std::chrono::steady_clock::now();
    q.limpar({0, 0, 0});
    desenho::desenhar_lista(q, lista);
    q.cantos_redondos();
    double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
    const uint8_t* nosso = q.rgb();

    std::vector<uint8_t> exato(size_t(TAM) * TAM * 3);
    referencia::desenhar(exato.data(), TAM, lista, TAM / 412.f);

    std::vector<uint8_t> editor = ler(pasta + "/" + nome + "-240.rgb");
    if (editor.size() != size_t(TAM) * TAM * 3) {
        std::printf("  FALTA %s-240.rgb (rode ferramentas/rosto-teste/gravar.mjs)\n", nome);
        return false;
    }

    Comparacao c_exato = comparar(nosso, exato.data());
    Comparacao c_editor = comparar(nosso, editor.data());
    Comparacao c_ref = comparar(exato.data(), editor.data());
    bool ok_exato = c_exato.ate4 >= EXATO_MIN_ATE4 && c_exato.media <= EXATO_MAX_MEDIA;
    bool ok_editor = c_editor.ate4 >= EDITOR_MIN_ATE4 && c_editor.media <= EDITOR_MAX_MEDIA;
    mostrar("placa x conta exata", c_exato, ok_exato);
    mostrar("placa x editor (navegador)", c_editor, ok_editor);
    std::printf("  (info)  conta exata x editor (navegador)  iguais (ate 4): %6.2f%%  media: %.3f  pior: %3d\n",
                c_ref.ate4, c_ref.media, c_ref.pior);
    std::printf("  tempo para desenhar no PC: %.2f ms\n", ms);

    // Imagem lado a lado: editor | conta exata | placa | diferença placa x exata (8 vezes)
    std::vector<uint8_t> lado(size_t(TAM) * 4 * TAM * 3);
    for (int y = 0; y < TAM; y++) {
        for (int x = 0; x < TAM; x++) {
            size_t i = (size_t(y) * TAM + x) * 3;
            uint8_t* l = lado.data() + (size_t(y) * TAM * 4 + x) * 3;
            for (int c = 0; c < 3; c++) {
                l[c] = editor[i + c];
                l[TAM * 3 + c] = exato[i + c];
                l[TAM * 6 + c] = nosso[i + c];
                int d8 = std::abs(int(nosso[i + c]) - int(exato[i + c])) * 8;
                l[TAM * 9 + c] = uint8_t(d8 > 255 ? 255 : d8);
            }
        }
    }
    salvar_png(pasta + "/saida/" + nome + "-placa.png", nosso, TAM, TAM);
    salvar_png(pasta + "/saida/" + nome + "-comparar.png", lado.data(), TAM * 4, TAM);
    if (FILE* f = fopen((pasta + "/saida/" + nome + "-placa.rgb").c_str(), "wb")) {
        fwrite(nosso, 1, size_t(TAM) * TAM * 3, f);
        fclose(f);
    }
    if (FILE* f = fopen((pasta + "/saida/" + nome + "-exato.rgb").c_str(), "wb")) {
        fwrite(exato.data(), 1, exato.size(), f);
        fclose(f);
    }
    return ok_exato && ok_editor;
}

}  // namespace

int main(int argc, char** argv) {
    preparar_crc();
    std::string pasta = argc > 1 ? argv[1] : ".";
    struct Cena { const char* nome; const desenho::Lista* lista; };
    const Cena cenas[] = {{"rosto", &rosto_teste::LISTA}, {"cartela", &cartela::LISTA}};
    bool passou = true;
    for (const Cena& c : cenas) passou = testar(c.nome, *c.lista, pasta) && passou;
    std::printf("RESULTADO: %s\n", passou ? "PASSOU" : "FALHOU");
    return passou ? 0 : 1;
}
