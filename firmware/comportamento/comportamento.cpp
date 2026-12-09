// Comportamento do bichinho: ver comportamento.h. Os números marcados "v1" vêm de astral_pet.h.
#include "comportamento.h"

#include <cmath>
#include <cstdarg>
#include <cstdio>

namespace comportamento {

namespace {

inline float limitar(float v, float a, float b) { return v < a ? a : (v > b ? b : v); }

constexpr double CUTUCADA_PAUSA = 2.0;  // depois disso sem cutucar, a irritação começa a passar

}  // namespace

const char* nome(Evento e) {
    switch (e) {
        case Evento::Cutucada: return "cutucada";
        case Evento::Carinho: return "carinho";
        case Evento::Chamado: return "chamado";
        case Evento::Tonto: return "tonto";
        case Evento::Barulho: return "barulho";
    }
    return "?";
}

Comportamento::Comportamento(nebulosa::Animador& anim, const nebulosa::Bichinho& b, Aviso aviso, uint32_t semente)
    : anim_(anim), b_(b), aviso_(aviso), sorteio_(semente ? semente : 7) {
    p_neutro_ = pose_ou("neutro", nullptr);
    if (p_neutro_ < 0) p_neutro_ = 0;
    p_feliz_ = pose_ou("feliz", "neutro");
    p_assustado_ = pose_ou("assustado", "neutro");
    p_sono_ = pose_ou("sono", "neutro");
    p_curioso_ = pose_ou("curioso", "neutro");
    p_bravo_ = pose_ou("bravo", "neutro");
    p_carinho_ = pose_ou("carinho", "feliz");
    p_saudade_ = pose_ou("saudade", "neutro");
    p_tonto_ = pose_ou("tonto", "assustado");  // a pose tonto chega na etapa 6
    // Personalidade: o inquieto irrita com menos cutucadas e se acalma mais devagar.
    const float r = limitar(b.pers.restless, 0, 1);
    limiar_bravo_ = 4 + int(std::floor(2 * (.5f - r) + .5f));  // 3 a 5; o padrão (0,31) dá 4
    calma_por_s_ = .25f + .5f * (1 - r);
}

float Comportamento::sortear() {
    uint32_t x = sorteio_;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    sorteio_ = x;
    return float(x >> 8) * (1.f / 16777216.f);
}

int Comportamento::pose_ou(const char* id, const char* reserva) const {
    int p = anim_.achar_pose(id);
    if (p < 0 && reserva) p = anim_.achar_pose(reserva);
    return p;
}

void Comportamento::avisar(const char* fmt, ...) const {
    if (!aviso_) return;
    char txt[160];
    va_list ap;
    va_start(ap, fmt);
    std::vsnprintf(txt, sizeof(txt), fmt, ap);
    va_end(ap);
    aviso_(txt);
}

void Comportamento::reagir(int pose, double segundos, double agora, const char* texto) {
    if (pose < 0) return;
    reacao_ = pose;
    reacao_ate_ = agora + segundos;
    if (fixa_ < 0) anim_.escolher_pose(pose);
    avisar("Reacao: %s por %.0f s (%s)", b_.poses[pose].id, segundos, texto);
}

const char* Comportamento::rosto() const {
    int p;
    if (fixa_ >= 0)
        p = fixa_;
    else if (reacao_ >= 0 && ultimo_passo_ < reacao_ate_)
        p = reacao_;
    else
        p = saudade_ ? p_saudade_ : (humor_ >= 85 ? p_feliz_ : p_neutro_);
    return b_.poses[p].id;
}

void Comportamento::fixar_pose(int pose) {
    fixa_ = (pose >= 0 && pose < b_.n_poses) ? pose : -1;
    if (fixa_ >= 0) anim_.escolher_pose(fixa_);
}

void Comportamento::fingir_sozinho(double segundos, double agora) {
    ultima_interacao_ = agora - segundos;
    saudade_ = false;  // o próximo passo decide de novo
}

void Comportamento::interagiu(double agora) { ultima_interacao_ = agora; }

// v1 NoteInteraction(true): se ele estava com saudade, comemora a volta.
bool Comportamento::boas_vindas(double agora) {
    interagiu(agora);
    if (!saudade_) return false;
    saudade_ = false;
    humor_ = limitar(humor_ + 6, 0, 100);
    reagir(p_carinho_, 5, agora, "Voce voltou! Que saudade!");
    return true;
}

void Comportamento::evento(Evento e, double agora) {
    switch (e) {
        case Evento::Cutucada: {  // docs/ux/toy.md, "Toque: carinho, olhar e cutucada"
            interagiu(agora);
            saudade_ = false;
            irritacao_ = limitar(irritacao_ + 1, 0, float(limiar_bravo_ + 5));
            const float k = irritacao_;
            if (k < 1.5f) {
                reagir(p_curioso_, 2, agora, "Ha? (1a cutucada: surpresa)");
                anim_.olhar_para(0, .35f, 2);
            } else if (k < limiar_bravo_) {
                anim_.piscar_agora(.4f);  // fecha os olhos num susto curto, sem trocar a pose
                avisar("Reacao: fecha o olho (cutucada %d)", int(k + .5f));
            } else if (k < limiar_bravo_ + 3) {
                humor_ = limitar(humor_ - 2, 0, 100);
                reagir(p_bravo_, 4, agora, "Para de cutucar!");
            } else {
                humor_ = limitar(humor_ - 2, 0, 100);
                reagir(p_bravo_, 8, agora, "Hmpf! (emburrado, vira o rosto)");
                anim_.olhar_para(sortear() < .5f ? -.9f : .9f, .3f, 8);
            }
            break;
        }
        case Evento::Carinho: {  // v1 Cuddle()
            const bool festa = boas_vindas(agora);
            irritacao_ = 0;
            if (agora - janela_carinho_ > CARINHO_JANELA) {
                janela_carinho_ = agora;
                carinhos_ = 0;
            }
            if (++carinhos_ >= CARINHO_DEMAIS && !festa && humor_ >= 30) {
                carinhos_ = 0;
                humor_ = limitar(humor_ - 3, 0, 100);
                reagir(p_bravo_, 3, agora, "Chega, chega! Ja deu!");
                break;
            }
            const bool bolado = humor_ < 30;
            humor_ = limitar(humor_ + 6, 0, 100);
            if (bolado && humor_ < 30) humor_ = 30;  // o primeiro carinho faz as pazes
            beijinho_ = !beijinho_;  // v1: alterna coraçõezinhos e beijinho
            if (!festa)
                reagir(beijinho_ ? p_feliz_ : p_carinho_, 4, agora,
                       bolado ? "Ta bom... fizemos as pazes." : (beijinho_ ? "Muah!" : "Carinho!"));
            break;
        }
        case Evento::Chamado: {  // apertar o BOOT: ele olha para você
            if (boas_vindas(agora)) break;
            anim_.olhar_para(0, .1f, 2.5f);
            if (humor_ < 30)
                reagir(p_bravo_, 3, agora, "Hmpf! Nao to falando com voce.");  // v1: bolado recusa
            else
                reagir(p_feliz_, 2.5, agora, "Oi!");
            break;
        }
        case Evento::Tonto: {  // v1 OnButtonPress(): muitos apertos seguidos
            interagiu(agora);
            saudade_ = false;
            ultimo_tonto_ = agora;
            humor_ = limitar(humor_ - 2, 0, 100);
            reagir(p_tonto_, 6, agora, "Para, para... to tonto!");
            break;
        }
        case Evento::Barulho: {  // v1 OnLoudNoise()
            humor_ = limitar(humor_ - 1, 0, 100);
            reagir(p_assustado_, 3, agora, "Ai! Que susto!");
            break;
        }
    }
}

void Comportamento::entradas(bool toque, bool boot, double agora) {
    // Sensor de toque: soltar antes de SEGURAR = cutucada; segurar = carinho.
    if (toque && !toque_.antes) {
        toque_.desde = agora;
        toque_.segurou = false;
    }
    if (toque && !toque_.segurou && agora - toque_.desde >= SEGURAR) {
        toque_.segurou = true;
        evento(Evento::Carinho, agora);
    }
    if (toque && toque_.segurou && agora - toque_.desde >= 3 && reacao_ != p_bravo_) {
        // carinho contínuo: ronronando, enquanto segurar
        if (reacao_ != p_carinho_) avisar("Reacao: ronronando (carinho continuo)");
        reacao_ = p_carinho_;
        reacao_ate_ = agora + 1.5;
        if (fixa_ < 0) anim_.escolher_pose(reacao_);
    }
    if (!toque && toque_.antes && !toque_.segurou) evento(Evento::Cutucada, agora);
    toque_.antes = toque;

    // BOOT: apertar = chamado; 7 apertos em 3 s = tonto; segurar = carinho (v1).
    if (boot && !boot_.antes) {
        boot_.desde = agora;
        boot_.segurou = false;
        if (agora - janela_apertos_ > TONTO_JANELA) {
            janela_apertos_ = agora;
            apertos_ = 0;
        }
        if (++apertos_ >= TONTO_APERTOS && agora - ultimo_tonto_ > TONTO_DESCANSO) {
            apertos_ = 0;
            evento(Evento::Tonto, agora);
        }
    }
    if (boot && !boot_.segurou && agora - boot_.desde >= SEGURAR) {
        boot_.segurou = true;
        evento(Evento::Carinho, agora);
    }
    if (!boot && boot_.antes && !boot_.segurou && apertos_ == 1) evento(Evento::Chamado, agora);
    boot_.antes = boot;
}

void Comportamento::passo(double agora) {
    const double dt = ultimo_passo_ < 0 ? 0 : agora - ultimo_passo_;
    ultimo_passo_ = agora;
    if (dt < 0) return;

    // a irritação das cutucadas passa depois de uma pausa
    if (agora - ultima_interacao_ > CUTUCADA_PAUSA)
        irritacao_ = limitar(irritacao_ - calma_por_s_ * float(dt), 0, 100);
    // v1: tédio leve (1 por hora) e saudade (mais 2 por hora)
    humor_ = limitar(humor_ - float((1 + (saudade_ ? 2 : 0)) * dt / 3600), 0, 100);

    // v1 CheckLonely(): 3 h sem ninguém = saudade
    if (!saudade_ && agora - ultima_interacao_ >= SOZINHO_ATE_SAUDADE) {
        saudade_ = true;
        reagir(p_saudade_, 6, agora, "Cade voce? To com saudade...");
    }

    // v1 MaybeIdleAnimation(): de vez em quando, parado e tranquilo, olha em volta, boceja ou assobia
    if (agora >= prox_vida_) {
        prox_vida_ = agora + 40 + sortear() * 50;  // a cada 40 a 90 s
        const bool reagindo = reacao_ >= 0 && agora < reacao_ate_;
        if (!reagindo && fixa_ < 0 && !saudade_ && humor_ >= 30) {
            const int n = humor_ >= 60 ? 3 : 2;
            const int k = int(sortear() * n);
            if (k == 0) {
                reagir(p_curioso_, 4, agora, "vida propria: olhando em volta");
                anim_.olhar_para(sortear() < .5f ? -.8f : .8f, sortear() * .6f - .3f, 2);
            } else if (k == 1) {
                reagir(p_sono_, 3, agora, "vida propria: bocejo");
            } else {
                reagir(p_feliz_, 3, agora, "vida propria: assobiando");
            }
        }
    }

    // mostra o rosto que ele quer
    const int quer = fixa_ >= 0 ? fixa_
                     : (reacao_ >= 0 && agora < reacao_ate_)
                         ? reacao_
                         : (saudade_ ? p_saudade_ : (humor_ >= 85 ? p_feliz_ : p_neutro_));
    if (quer != anim_.pose()) anim_.escolher_pose(quer);
}

}  // namespace comportamento
