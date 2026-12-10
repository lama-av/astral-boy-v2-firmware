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
        case Evento::Queda: return "queda";
        case Evento::Virado: return "virado";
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
    p_tonto_ = pose_ou("tonto", "assustado");  // espécies sem a pose tonto usam assustado
    p_danca_ = pose_ou("dancando", "feliz");   // e sem dançando, feliz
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
    tocar(sons::Som::Jingle);  // v1: musiquinha de comemoração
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
            if (!festa) {
                reagir(beijinho_ ? p_feliz_ : p_carinho_, 4, agora,
                       bolado ? "Ta bom... fizemos as pazes." : (beijinho_ ? "Muah!" : "Carinho!"));
                tocar(sons::Som::Carinho);
            }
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
            tocar(sons::Som::Susto);
            break;
        }
        case Evento::Queda: {  // docs/ux/toy.md: queda = assustado
            interagiu(agora);
            humor_ = limitar(humor_ - 1, 0, 100);
            reagir(p_assustado_, 3, agora, "Aaah! To caindo!");
            anim_.olhar_para(0, -.8f, 1.5f);  // olha para cima, de olho arregalado
            tocar(sons::Som::Susto);
            break;
        }
        case Evento::Virado: {  // docs/ux/toy.md: Eclipse (emburrado) + silencioso rápido
            interagiu(agora);
            silencioso_ = !silencioso_;
            reagir(p_bravo_, 4, agora,
                   silencioso_ ? "Hmpf, de cabeca para baixo... (silencioso: sem som)"
                               : "Hmpf, de novo?! (som ligado de volta)");
            anim_.olhar_para(sortear() < .5f ? -.9f : .9f, .3f, 4);  // olhos de lado, emburrado
            if (!silencioso_) tocar(sons::Som::Carinho);  // um somzinho para mostrar que voltou
            break;
        }
    }
}

void Comportamento::olhos_movimento(float x, float y) {
    if (std::fabs(x) < .08f && std::fabs(y) < .08f) return;  // parado: o olhar passeia sozinho
    anim_.olhar_para(x, y, .25f);
}

void Comportamento::musica(float bpm, double batida, double agora) {
    if (!dancando(agora)) {  // começou agora
        avisar("Reacao: dancando! (que som! %.0f batidas por minuto)", bpm);
        if (agora - ultimo_bonus_musica_ > 10 * 60) {  // v1: música alegra, no máximo a cada 10 min
            ultimo_bonus_musica_ = agora;
            humor_ = limitar(humor_ + 3, 0, 100);
        }
    }
    interagiu(agora);  // v1: música rolando = alguém por perto
    if (bpm > 30) {
        danca_bpm_ = bpm;
        danca_batida_ = batida;
    }
    danca_ate_ = agora + 3;
}

void Comportamento::dancar(double agora) {
    if (dancando(agora)) return;  // já está dançando
    const double segundos = sons::DANCA_COMPASSOS * 4 * 60.0 / sons::DANCA_BPM;
    tocar(sons::Som::Danca);
    danca_bpm_ = sons::DANCA_BPM;
    danca_batida_ = agora + .05;  // a música começa a sair do alto-falante uns 50 ms depois
    danca_ate_ = agora + segundos;
    humor_ = limitar(humor_ + 2, 0, 100);
    interagiu(agora);
    avisar("Reacao: dancando a musica dele (%.0f s)", segundos);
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

    // BOOT: apertar = chamado; 7 apertos em 3 s = tonto. Segurar não é carinho (o carinho é só do
    // toque): segurar 5 s faz nascer um bichinho novo, e isso mora no main.cpp (feature de teste).
    // Segurar e soltar não vira chamado.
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
    if (boot && !boot_.segurou && agora - boot_.desde >= SEGURAR) boot_.segurou = true;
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

    // mostra o rosto que ele quer: reação > dança > rosto de base
    const bool reagindo = reacao_ >= 0 && agora < reacao_ate_;
    const bool danca = dancando(agora) && !reagindo && fixa_ < 0;
    const int quer = fixa_ >= 0 ? fixa_
                     : reagindo ? reacao_
                     : danca    ? p_danca_
                                : (saudade_ ? p_saudade_ : (humor_ >= 85 ? p_feliz_ : p_neutro_));
    if (quer != anim_.pose()) anim_.escolher_pose(quer);
    if (danca)  // batida no relógio do animador
        anim_.dancar(danca_bpm_, anim_.tempo() + float(danca_batida_ - agora), float(danca_ate_ - agora));
    else if (anim_.dancando())
        anim_.parar_danca();
}

}  // namespace comportamento
