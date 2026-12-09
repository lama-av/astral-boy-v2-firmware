// Animador de um bichinho: molas, piscar, olhar que passeia, respiração e troca de pose.
// Tradução da classe Face e do laço frame() do editor Nebulosa (sem física e sem seguir o mouse).
// C++ puro: roda igual na placa e no PC.
#pragma once
#include <cstdint>

#include "especie.h"
#include "rosto.h"

namespace nebulosa {

class Animador {
public:
    // `semente` muda só o sorteio do olhar e das piscadas (o rosto é sempre o mesmo).
    Animador(const Bichinho& b, uint32_t semente = 1);

    // Troca de pose (número em b.poses). As molas levam o rosto até ela.
    void escolher_pose(int i);
    int pose() const { return pose_; }
    // Procura a pose pelo id ("feliz", "sono"...). Devolve -1 se não existir.
    int achar_pose(const char* id) const;

    // Pisca agora. `duracao` em segundos; 0 = piscada normal do bichinho.
    void piscar_agora(float duracao = 0.f);
    // Olha para (x, y) (-1 a 1) por `segundos`, no lugar do olhar que passeia.
    void olhar_para(float x, float y, float segundos);
    // Dança no ritmo por `segundos`: o rosto desce em cada batida e inclina para um lado e para o
    // outro. `batida` = um instante (no relógio de tempo()) em que cai uma batida.
    void dancar(float bpm, float batida, float segundos);
    void parar_danca() {  // sai em 0,3 s
        if (danca_.ate > tempo_ + .3f) danca_.ate = tempo_ + .3f;
    }
    bool dancando() const { return tempo_ < danca_.ate; }

    // Física do rosto (olhos, boca, pupilas e bochechas soltos, presos pela moldura). As forças
    // vêm do acelerômetro; ver fisica.h. Sem chamar isto, o rosto fica igual ao editor sem física.
    void sentir(float gx, float gy, float ax, float ay, bool livre, float ix = 0, float iy = 0) {
        com_fisica_ = true;
        fisica_.sentir(gx, gy, ax, ay, livre, ix, iy);
    }

    // Anda `dt` segundos (o editor limita a 0,05 s por passo).
    void passo(float dt);

    // Monta o rosto deste instante na cena.
    void montar(Cena& cena) const;

    float tempo() const { return tempo_; }

private:
    void alvo(float T[N_EIXOS]) const;
    void passo_formas(float dt);

    struct Mola {
        float x, v;
    };
    const Bichinho& b_;
    Fisica fisica_;
    bool com_fisica_ = false;
    int pose_ = 0;
    float tempo_ = 0.f;
    Mola mola_[N_EIXOS];
    Morph morph_[N_SLOTS];
    float extras_[N_EXTRAS] = {0, 0, 1, 0, 1};
    struct {
        float inicio = -9.f, dur = .17f, prox = 1.f;
        bool de_novo = false;
    } piscar_;
    struct {
        float x = 0.f, y = 0.f, prox = 0.f;
    } sacada_;
    struct {
        float x = 0.f, y = 0.f, ate = -1.f;
    } olhar_;
    struct {
        float bpm = 120.f, batida = 0.f, inicio = -9.f, ate = -1.f;
    } danca_;
    float fase_[3];
    uint32_t sorteio_;
    float sortear();  // 0..1, como Math.random
};

}  // namespace nebulosa
