// Ouvidos do bichinho: ver ouvidos.h. Os números e a ordem das contas são os de astral_ears.h (v1).
#include "ouvidos.h"

#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdio>

namespace ouvidos {

Ouvidos::Ouvidos(Aviso aviso) : aviso_(aviso) {}

void Ouvidos::avisar(const char* fmt, ...) const {
    if (!aviso_) return;
    char txt[160];
    va_list ap;
    va_start(ap, fmt);
    std::vsnprintf(txt, sizeof(txt), fmt, ap);
    va_end(ap);
    aviso_(txt);
}

float Ouvidos::volume(int k) const { return env_[(pos_ - k + JANELA) % JANELA]; }

Ouviu Ouvidos::pedaco(const int16_t* pcm, double agora, bool proprio_som) {
    if (proprio_som) {  // a musiquinha dele mesmo: não é susto nem música de fora
        ultima_musica_ = agora;
        musica_ = false;
        acertos_ = 0;
        candidato_ = 0;
        return Ouviu::Nada;
    }
    // volume sem o "desvio" constante do microfone (DC): só a parte que vibra
    double media = 0;
    for (int i = 0; i < PEDACO; i++) media += pcm[i];
    media /= PEDACO;
    double soma = 0;
    for (int i = 0; i < PEDACO; i++) {
        const double d = pcm[i] - media;
        soma += d * d;
    }
    const float rms = float(std::sqrt(soma / PEDACO));

    // média dos últimos 0,5 s antes deste pedaço (para saber se estava quieto)
    float recente = 0;
    for (int k = 1; k <= 50; k++) recente += volume(k);
    recente /= 50.0f;

    env_[pos_] = rms;
    pos_ = (pos_ + 1) % JANELA;
    pedacos_++;
    pico_log_ = std::max(pico_log_, rms);

    Ouviu ouviu = Ouviu::Nada;
    // susto = salto repentino em relação ao meio segundo anterior (não depende do fundo)...
    if (candidato_ == 0 && pedacos_ > 100 && rms > SUSTO_MIN && rms > recente * SUSTO_RAZAO && !musica_ &&
        agora - ultima_musica_ > 5 && agora - ultimo_susto_ > 30) {
        candidato_ = 1;  // ...que precisa sumir rápido (palma, batida); voz continua alta
        candidato_pico_ = rms;
        candidato_antes_ = recente;
    } else if (candidato_ > 0) {
        candidato_pico_ = std::max(candidato_pico_, rms);
        if (++candidato_ >= 12) {  // 120 ms depois do pico
            float cauda = 0;
            for (int k = 1; k <= 4; k++) cauda += volume(k);
            cauda /= 4;
            candidato_ = 0;
            if (cauda < candidato_pico_ * 0.30f) {
                ultimo_susto_ = agora;
                avisar("Ouvidos: susto! volume %d (antes %d, depois %d)", int(candidato_pico_), int(candidato_antes_),
                       int(cauda));
                ouviu = Ouviu::Susto;
            } else {
                avisar("Ouvidos: som alto mas continuo (voz?), sem susto (pico %d, depois %d)", int(candidato_pico_),
                       int(cauda));
            }
        }
    }

    if (pedacos_ % ANALISA_A_CADA == 0 && pedacos_ >= JANELA) {
        const Ouviu m = analisar_musica(agora);
        if (ouviu == Ouviu::Nada) ouviu = m;
    }
    if (falar_numeros && pedacos_ % 1000 == 0) {  // a cada 10 s: números para calibrar
        avisar("Ouvidos: fundo %d, pico %d, alto %d%%, batida %.2f, musica %d, %.0f bpm", int(fundo_), int(pico_log_),
               int(alto_log_ * 100), batida_log_, int(musica_), bpm_);
        pico_log_ = 0;
    }
    return ouviu;
}

Ouviu Ouvidos::analisar_musica(double agora) {
    // Fundo = nível dos 20% de momentos mais quietos dos últimos 6 s. Desce na hora; sobe devagar
    // (~1 min), assim uma música longa não vira "fundo".
    std::copy(env_, env_ + JANELA, ordenado_);
    std::nth_element(ordenado_, ordenado_ + JANELA / 5, ordenado_ + JANELA);
    const float p20 = std::max(ordenado_[JANELA / 5], 30.0f);
    if (fundo_ <= 0 || p20 < fundo_)
        fundo_ = p20;
    else
        fundo_ += (p20 - fundo_) * 0.01f;

    // janela em ordem cronológica: env_[(pos_ + i) % JANELA], i = 0 é o mais antigo
    float media = 0;
    int altos = 0;
    const float nivel_alto = std::max(MUSICA_MIN, fundo_ * MUSICA_RAZAO);
    for (int i = 0; i < JANELA; i++) {
        const float v = env_[(pos_ + i) % JANELA];
        media += v;
        if (v > nivel_alto) altos++;
    }
    media /= JANELA;
    const float frac_alto = float(altos) / JANELA;

    float batida = 0;
    if (media > nivel_alto) {  // calcula a batida sempre que tem som (o número ajuda a calibrar)
        // autocorrelação do volume (sem a média) para atrasos de 0,3 a 0,8 s
        float r0 = 0;
        for (int i = 0; i < JANELA; i++) {
            const float d = env_[i] - media;
            r0 += d * d;
        }
        if (r0 > 0) {
            constexpr int MENOR = 30, MAIOR = 80;
            float r[MAIOR + 2] = {};
            int melhor = 0;
            for (int atraso = MENOR - 1; atraso <= MAIOR + 1; atraso++) {
                float s = 0;
                for (int i = 0; i + atraso < JANELA; i++)
                    s += (env_[(pos_ + i) % JANELA] - media) * (env_[(pos_ + i + atraso) % JANELA] - media);
                r[atraso] = s / r0;
                if (atraso >= MENOR && atraso <= MAIOR && r[atraso] > batida) {
                    batida = r[atraso];  // v1: a batida é o maior valor nesta faixa
                    melhor = atraso;
                }
            }
            // Novo na v2: andamento e instante da batida (para dançar no ritmo).
            if (melhor > 0 && batida >= 0.15f) {
                // período com fração (parábola pelos três vizinhos do pico)
                const float a = r[melhor - 1], b = r[melhor], c = r[melhor + 1];
                const float den = a - 2 * b + c;
                float periodo = float(melhor);
                if (den < 0) periodo += std::clamp(.5f * (a - c) / den, -.5f, .5f);
                // dobra a janela no período: onde o volume mais sobe (começo da batida) é a batida
                constexpr int MAX_BINS = MAIOR + 1;
                float soma[MAX_BINS] = {};
                const int bins = int(periodo + .5f);
                float anterior = env_[pos_ % JANELA];
                for (int i = 1; i < JANELA; i++) {
                    const float v = env_[(pos_ + i) % JANELA];
                    const float sobe = v > anterior ? v - anterior : 0;
                    anterior = v;
                    int bin = int(std::fmod(float(i), periodo));
                    if (bin >= bins) bin = bins - 1;
                    soma[bin] += sobe;
                }
                int pico = 0;
                float maior = -1;
                for (int k = 0; k < bins; k++) {  // suaviza com os vizinhos
                    const float s = soma[(k + bins - 1) % bins] * .5f + soma[k] + soma[(k + 1) % bins] * .5f;
                    if (s > maior) {
                        maior = s;
                        pico = k;
                    }
                }
                bpm_ = 6000.0f / periodo;
                batida_ = agora - (JANELA - 1 - pico) * 0.01;  // pedaço i termina em agora - (JANELA-1-i) * 10 ms
            }
        }
    }
    batida_log_ = batida;
    alto_log_ = frac_alto;

    // Para COMEÇAR precisa de som contínuo + batida; para CONTINUAR basta o som seguir contínuo
    // (a força da batida oscila muito de um trecho da música para outro).
    bool parece = musica_ ? frac_alto >= 0.50f : (frac_alto >= MUSICA_ALTO && batida >= MUSICA_BATIDA);
    if (agora - ultima_musica_ < 4) parece = false;  // logo depois da musiquinha dele, o eco não conta
    if (parece) {
        erros_ = 0;
        if (++acertos_ >= 2 && !musica_) {  // 1 s seguido parecendo música
            musica_ = true;
            avisar("Ouvidos: musica! (batida %.2f, %d%% alto, %.0f bpm)", batida, int(frac_alto * 100), bpm_);
        }
    } else {
        acertos_ = 0;
        if (musica_ && ++erros_ >= 6) {  // 3 s sem música
            musica_ = false;
            ultima_musica_ = agora;
            avisar("Ouvidos: a musica parou");
            return Ouviu::MusicaParou;
        }
    }
    return musica_ ? Ouviu::Musica : Ouviu::Nada;
}

}  // namespace ouvidos
