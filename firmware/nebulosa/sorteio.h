// Sorteio G1 na placa (etapa 6): do código do bichinho (AB-XXXX-XXXX-C) ao rosto, igual ao editor.
// Tradução de genome(), phenotype() e fxVarFor() do editor Nebulosa, conta por conta, em double,
// na mesma ordem (o teste dourado, testes/pc/teste_sorteio.cpp, confere 1.000 DNAs).
//
// Duas partes:
//  - o PACOTE da espécie (Ed1): genes, personalidade, raridades, arquétipos, formas desenhadas e
//    poses. Vem do editor (exportarPacoteToy) e congela no lançamento da edição.
//  - o SORTEIO (G1): as contas deste arquivo e as constantes do .cpp. Congela no lançamento e
//    nunca muda depois (regra 5 do CLAUDE.md). Ainda NÃO está congelado.
//
// C++ puro: roda igual na placa e no PC.
#pragma once
#include <cstdint>

#include "especie.h"

namespace nebulosa {

inline constexpr int FORMATO_PACOTE = 1;  // TOY_PACOTE_FORMATO no editor
inline constexpr int MAX_OPCOES = 8;      // opções de um gene de categoria
inline constexpr int MAX_TRACOS = 12;     // traços de personalidade
inline constexpr int MAX_FORMAS_BICHO = 16;
inline constexpr int MAX_POSES = 24;

enum Nivel : int { COMUM, INCOMUM, RARO, EPICO, LENDARIO, N_NIVEIS };
enum Edicao : int { PETG, RESINA, N_EDICOES };

const char* nome_nivel(int nivel);
const char* nome_edicao(int edicao);

// ---- Pacote da espécie ----

struct GeneForma {
    const char* id;
    bool sino;  // true: número entre min e max (sino); false: categoria (opções com nível)
    double min, max;
    int n;  // opções da categoria
    double valores[MAX_OPCOES];
    int nivel[MAX_OPCOES];
    bool ativo[MAX_OPCOES];
};

struct Traco {  // um traço de personalidade
    const char* id;
    double min, max;
};

struct Raridade {
    const char* id;
    double pct[N_EDICOES];  // chance em %
};

struct Arquetipo {
    const char* id;
    double hue;
    double p[MAX_TRACOS];  // personalidade média, na ordem dos traços
};

// Um efeito de forma, antes da variação de cada bichinho.
struct FxPacote {
    int j;     // posição na lista do editor (entra na conta da variação)
    int tipo;  // TipoFx
    double amp, freq, vel, escala, larg, passo, fps, desloc;
    double var;  // quanto cada bichinho varia (0,3 = ±30%)
    int tem;     // bits: amp, freq, vel, escala, larg, passo existem (só esses variam)
};

struct FormaPacote {
    const char* id;
    int slot;  // Slot (olho, boca, pupila, bochecha); -1 = nenhum
    bool geracao;  // entra no sorteio do gene
    int nivel;
    bool tem_pontos;  // false: o editor não tem pontos para ela (fica o desenho procedural)
    desenho::Ponto pts[PONTOS_FORMA];
    desenho::Ponto pts_m[PONTOS_FORMA];
    bool traco_estilo;
    float traco;
    bool pupila, espelhar;
    float gap;
    int n_fx;
    FxPacote fx[MAX_FX];
    int repouso;
    float repouso_amp;
};

struct PosePacote {
    const char* id;
    const char* nome;
    float d[N_EIXOS];
    float extras[N_EXTRAS];
    int16_t formas[N_SLOTS];  // forma do pacote; -1 = a do bichinho; -2 = procedural
};

struct Pacote {
    const GeneForma* genes;
    int n_genes;
    const Traco* tracos;
    int n_tracos;
    const Raridade* raridades;
    int n_raridades;
    const Arquetipo* arquetipos;
    int n_arquetipos;
    double desvio, corte;
    double pesos[N_NIVEIS][N_EDICOES];
    double fundo_claro[N_EDICOES];
    double bochechas_dif[N_EDICOES];
    const FormaPacote* formas;
    int n_formas;
    const PosePacote* poses;
    int n_poses;
};

// ---- Bichinho nascido ----

// Um bichinho sorteado: o Bichinho que o animador usa e a memória dele (~30 KB).
struct Nascido {
    Bichinho b;
    char codigo[16];
    int nivel;
    int arquetipo, edicao;
    double tracos[MAX_TRACOS];  // personalidade inteira (também atraso, limiar, carência...)
    Forma formas[MAX_FORMAS_BICHO];
    const char* ids[MAX_FORMAS_BICHO];  // id de cada forma (para o teste e o monitor)
    Pose poses[MAX_POSES];
};

// Faz o bichinho do código. `codigo`: "AB-3F9C-21E7-P", "3F9C-21E7" ou "3F9C21E7" (o
// verificador, se vier, precisa bater). Devolve nullptr se deu certo, ou o motivo do erro.
const char* nascer(const Pacote& p, const char* codigo, int arquetipo, int edicao, Nascido& n);

// Lê um código; escreve os 8 dígitos em `hex` (com o \0). false se não for um código válido.
bool ler_codigo(const char* texto, char hex[9]);
char verificador(const char* hex8);
uint32_t hash32(const char* s);
int achar_arquetipo(const Pacote& p, const char* id);  // -1 se não existir
int achar_edicao(const char* id);                       // "petg" ou "resina"; -1 se não

}  // namespace nebulosa
