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
        case Evento::Plugou: return "plugou";
        case Evento::Marco: return "marco";
        case Evento::Conheceu: return "conheceu";
        case Evento::Reviu: return "reviu";
        case Evento::Brincou: return "brincou";
        case Evento::Tchau: return "tchau";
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
    p_faminto_ = pose_ou("faminto", "saudade");
    p_comendo_ = pose_ou("comendo", "feliz");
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
    ociosa_ = Ociosa::Nada;
    reacao_ = pose;
    reacao_ate_ = agora + segundos;
    if (fixa_ < 0) anim_.escolher_pose(pose);
    avisar("Reacao: %s por %.0f s (%s)", b_.poses[pose].id, segundos, texto);
}

int Comportamento::base() const {
    return fome_ ? p_faminto_ : saudade_ ? p_saudade_ : humor_ >= 85 ? p_feliz_ : p_neutro_;
}

void Comportamento::fome(bool sim) {
    if (sim != fome_) avisar(sim ? "Reacao: com fome (bateria baixa)" : "Reacao: a fome passou");
    fome_ = sim;
}

const char* Comportamento::rosto() const {
    int p;
    if (fixa_ >= 0)
        p = fixa_;
    else if (reacao_ >= 0 && ultimo_passo_ < reacao_ate_)
        p = reacao_;
    else
        p = base();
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
        case Evento::Chamado: {  // comando `chamar`: ele olha para você
            if (boas_vindas(agora)) break;
            anim_.olhar_para(0, .1f, 2.5f);
            if (humor_ < 30)
                reagir(p_bravo_, 3, agora, "Hmpf! Nao to falando com voce.");  // v1: bolado recusa
            else
                reagir(p_feliz_, 2.5, agora, "Oi!");
            break;
        }
        case Evento::Tonto: {  // sacudir demais (na v1: muitos apertos no botão)
            interagiu(agora);
            saudade_ = false;
            if (reacao_ != p_tonto_ || agora >= reacao_ate_) humor_ = limitar(humor_ - 2, 0, 100);
            reagir(p_tonto_, 3 + 2 * limitar(b_.pers.restless, 0, 1), agora, "Para, para... to tonto!");  // 3 a 5 s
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
        case Evento::Virado: {  // confuso; a pose `confuso` ainda não existe, então usa curioso
            interagiu(agora);
            reagir(p_curioso_, 1.4, agora, "Ha? Ta tudo de cabeca para baixo...");
            break;
        }
        case Evento::Marco: {  // ninguém precisou aparecer: não conta como interação
            reagir(p_feliz_, FESTA, agora, "Festa! Mais um marco!");
            tocar(sons::Som::Jingle);
            ociosa_ = Ociosa::Cantarolar;  // balança, feliz
            ociosa_em_ = agora;
            break;
        }
        case Evento::Brincou:
        case Evento::Tchau: {
            const bool fim = e == Evento::Brincou;
            interagiu(agora);
            saudade_ = false;
            humor_ = limitar(humor_ + (fim ? 8 : 4), 0, 100);
            reagir(fim ? p_feliz_ : p_curioso_, 4, agora, fim ? "Que brincadeira boa!" : "Ue, ja vai? Tchau!");
            if (fim) tocar(sons::Som::Carinho);
            break;
        }
        case Evento::Conheceu:
        case Evento::Reviu: {  // docs/ux/toy.md: ao pegar o aparelho, ele olha para cima
            const bool novo = e == Evento::Conheceu;
            humor_ = limitar(humor_ + 3, 0, 100);
            reagir(novo ? p_curioso_ : p_feliz_, 4, agora, novo ? "Conheci alguem!" : "Revi um conhecido!");
            anim_.olhar_para(0, -.8f, 3);
            break;
        }
        case Evento::Plugou: {
            interagiu(agora);
            saudade_ = false;
            fome_ = false;
            reagir(p_comendo_, COMENDO, agora, "Nham nham! (ligou na energia)");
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

void Comportamento::entradas(bool toque, double agora) {
    // Sensor de toque: soltar antes de SEGURAR = cutucada; segurar = carinho.
    if (toque && !toque_.antes) {
        toque_.desde = agora;
        toque_.segurou = false;
    }
    if (toque && !toque_.segurou && agora - toque_.desde >= segurar_) {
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
}

void Comportamento::ociosa(double agora) {
    const float r = limitar(b_.pers.restless, 0, 1);
    float peso[4] = {0, .5f + r, (1.5f - r) * (noite_ ? 2.f : 1.f), humor_ >= 60 ? .5f + humor_ / 100 : 0};
    peso[int(ultima_ociosa_)] = 0;
    float s = sortear() * (peso[1] + peso[2] + peso[3]);
    int k = 1;
    while (k < 3 && (peso[k] <= 0 || s >= peso[k])) s -= peso[k++];
    if (peso[k] <= 0) k = peso[1] > 0 ? 1 : 2;
    const Ociosa o = Ociosa(k);
    if (o == Ociosa::Olhar) reagir(p_curioso_, 5.6, agora, "ocioso: olhando em volta");
    if (o == Ociosa::Bocejo) reagir(p_sono_, 3, agora, "ocioso: bocejo");
    if (o == Ociosa::Cantarolar) reagir(p_feliz_, 6, agora, "ocioso: cantarolando");
    ociosa_ = ultima_ociosa_ = o;
    ociosa_em_ = agora;
    olhada_ = -1;
    lado_ = sortear() < .5f ? -1.f : 1.f;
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

    // v1 MaybeIdleAnimation(): de vez em quando, parado e tranquilo, faz uma coisinha sozinho
    if (agora >= prox_vida_) {
        prox_vida_ = agora + 20 + sortear() * 40;  // a cada 20 a 60 s
        const bool ocupado = (reacao_ >= 0 && agora < reacao_ate_) || dancando(agora);
        if (!ocupado && fixa_ < 0 && !saudade_ && !fome_ && humor_ >= 30) ociosa(agora);
    }
    if (ociosa_ != Ociosa::Nada && dancando(agora)) ociosa_ = Ociosa::Nada, reacao_ate_ = agora;  // música de verdade
    if (ociosa_ == Ociosa::Olhar && agora < reacao_ate_) {  // um lado, o alto, o outro lado, o meio
        static constexpr float OLHADAS[4][2] = {{.85f, .1f}, {.3f, -.6f}, {-.85f, .05f}, {0, 0}};
        const int k = int((agora - ociosa_em_) / 1.4);
        if (k != olhada_ && k < 4) {
            olhada_ = k;
            anim_.olhar_para(lado_ * OLHADAS[k][0], OLHADAS[k][1], 1.5f);
        }
    }

    // mostra o rosto que ele quer: reação > dança > rosto de base
    const bool reagindo = reacao_ >= 0 && agora < reacao_ate_;
    const bool danca = dancando(agora) && !reagindo && fixa_ < 0;
    const int quer = fixa_ >= 0 ? fixa_
                     : reagindo ? reacao_
                     : danca    ? p_danca_
                                : base();
    if (quer != anim_.pose()) anim_.escolher_pose(quer);
    if (danca)  // batida no relógio do animador
        anim_.dancar(danca_bpm_, anim_.tempo() + float(danca_batida_ - agora), float(danca_ate_ - agora));
    else if (ociosa_ == Ociosa::Cantarolar && reagindo && reacao_ == p_feliz_ && fixa_ < 0)
        anim_.dancar(76, anim_.tempo() + float(ociosa_em_ - agora), float(reacao_ate_ - agora));
    else if (anim_.dancando())
        anim_.parar_danca();
}

}  // namespace comportamento
