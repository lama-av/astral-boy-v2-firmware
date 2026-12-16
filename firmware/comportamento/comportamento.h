// Comportamento do bichinho (etapa 4): transforma o que acontece (toque, botão BOOT, barulho,
// tempo sozinho) em reações no rosto. "Ele não responde, ele reage" (docs/ux/toy.md).
//
// Regras: as de React() da v1 (astral_pet.h, lama-av/astral-boy) que não são punição, mais a
// cutucada de docs/ux/toy.md. Ficaram de fora da v1: fome, energia, saúde e desmaio (a v2 nunca
// pune), pomodoro, conversa com IA, clima e internet.
//
// C++ puro, sem nada de placa: roda igual na placa e no PC (testes/pc/teste_comportamento.cpp).
#pragma once
#include <cstdint>

#include "animador.h"
#include "especie.h"
#include "sons.h"

namespace comportamento {

// Coisas que acontecem. Os gestos do toque viram estes eventos em entradas(); os comandos
// seriais, os ouvidos e o acelerômetro chamam evento() direto. O BOOT não entra aqui: na dev240
// ele só faz nascer um bichinho novo (feature de teste, em main.cpp).
enum class Evento {
    Cutucada,  // toque rápido no sensor de toque
    Carinho,   // segurar o toque
    Chamado,   // ele olha para você (comando `chamar`; o BOOT não chama mais)
    Tonto,     // sacudir demais (acelerômetro) ou comando `tonto`
    Barulho,   // barulho alto de repente
    Queda,     // acelerômetro: caiu (queda livre)
    Virado,    // acelerômetro: de cabeça para baixo por 1 s (fica confuso)
    Plugou,    // ligaram na energia: come um pouco
    Marco,     // fez 7, 30 ou 100 dias: festa
    Conheceu,  // conheceu outro toy enquanto ninguém olhava, e agora conta
    Reviu,     // o mesmo, com um conhecido
    Brincou,   // brincou com outro toy até o fim
    Tchau,     // o amigo foi embora no meio da brincadeira
};

const char* nome(Evento e);

class Comportamento {
public:
    // `aviso` recebe cada reação em texto (para o monitor serial); pode ser nullptr.
    using Aviso = void (*)(const char* texto);
    Comportamento(nebulosa::Animador& anim, const nebulosa::Bichinho& b, Aviso aviso = nullptr,
                  uint32_t semente = 7);

    // Estado do toque neste quadro (true = encostando). Reconhece cutucada e carinho.
    // `agora` em segundos desde que ligou.
    void entradas(bool toque, double agora);
    // Quanto tempo de dedo parado vira carinho (Eu -> Ajustes -> Toque).
    void segurar_para_carinho(float s) { segurar_ = s; }

    // Um evento direto (comandos seriais, ouvidos, acelerômetro).
    void evento(Evento e, double agora);

    // Os ouvidos ouviram música (chamar a cada 0,5 s enquanto ela toca): dança no ritmo até 3 s
    // depois do último aviso (v1 MusicTick). `batida` = instante de uma batida, no relógio `agora`.
    void musica(float bpm, double batida, double agora);
    // Toca a música da dança e dança junto (v1 StartDance).
    void dancar(double agora);
    bool dancando(double agora) const { return agora < danca_ate_; }

    // O acelerômetro diz para onde os olhos escorregam (-1 a 1; y positivo = para baixo).
    // Chamar todo quadro. Perto do meio, o olhar volta a passear sozinho.
    void olhos_movimento(float x, float y);

    // Silencioso (Eu -> Ajustes): reage sem tocar som.
    void silenciar(bool s) { silencioso_ = s; }
    bool silencioso() const { return silencioso_; }

    // Bateria baixa = cara de fome no lugar do rosto de base. Nunca é punição: o humor não muda e
    // ele continua reagindo a tudo.
    void fome(bool sim);
    bool com_fome() const { return fome_; }

    // Quem toca os sons (na placa, a tarefa do alto-falante). Sem isto, ele reage calado.
    using Tocar = void (*)(sons::Som som);
    void ao_tocar(Tocar t) { tocar_ = t; }

    // Relógios: fim da reação, irritação passando, saudade, vida própria. Chamar todo quadro,
    // antes do animador andar.
    void passo(double agora);

    // Pose fixa (comando `pose <nome>`): o comportamento para até `pose auto` (-1).
    void fixar_pose(int pose);
    bool pose_fixa() const { return fixa_ >= 0; }

    // Para testar a saudade sem esperar 3 h: finge que ninguém aparece há `segundos`.
    void fingir_sozinho(double segundos, double agora);

    // Animações ociosas: a cada 20 a 60 s, uma destas, nunca a mesma duas vezes seguidas e sem som.
    // O peso vem da personalidade e do humor; à noite ele boceja mais.
    enum class Ociosa : uint8_t { Nada, Olhar, Bocejo, Cantarolar };
    void ociosa(double agora);
    Ociosa ultima_ociosa() const { return ultima_ociosa_; }
    void noite(bool sim) { noite_ = sim; }

    float humor() const { return humor_; }
    bool com_saudade() const { return saudade_; }
    float irritacao() const { return irritacao_; }
    const char* rosto() const;  // id da pose que ele quer mostrar agora

    // Números das regras (públicos para o teste no PC conferir).
    static constexpr double SOZINHO_ATE_SAUDADE = 3 * 3600.0;  // v1: 3 h sem ninguém
    static constexpr float SEGURAR = 0.6f;  // soltar antes disso = cutucada; segurar = carinho
    static constexpr double FESTA = 6.0;     // s de festa num marco
    static constexpr double COMENDO = 12.0;  // s comendo ao ligar na energia
    static constexpr int CARINHO_DEMAIS = 5;      // v1: 5 carinhos em 40 s = "chega!"
    static constexpr double CARINHO_JANELA = 40.0;

private:
    void reagir(int pose, double segundos, double agora, const char* texto);
    int base() const;  // a pose de quando nada está acontecendo
    int pose_ou(const char* id, const char* reserva) const;
    void interagiu(double agora);
    bool boas_vindas(double agora);  // dono voltou depois da saudade
    void avisar(const char* fmt, ...) const;
    float sortear();
    void tocar(sons::Som s) const {
        if (tocar_ && !silencioso_) tocar_(s);
    }

    nebulosa::Animador& anim_;
    const nebulosa::Bichinho& b_;
    Aviso aviso_;
    Tocar tocar_ = nullptr;
    bool silencioso_ = false;
    float segurar_ = SEGURAR;
    uint32_t sorteio_;

    // poses usadas (procuradas pelo id uma vez)
    int p_neutro_, p_feliz_, p_assustado_, p_sono_, p_curioso_, p_bravo_, p_carinho_, p_saudade_, p_tonto_, p_danca_, p_faminto_, p_comendo_;

    int fixa_ = -1;
    int reacao_ = -1;          // pose da reação do momento
    double reacao_ate_ = 0;
    double ultimo_passo_ = -1;

    float humor_ = 80;         // 0 a 100, como na v1 (começa em 80)
    bool saudade_ = false;
    bool fome_ = false;
    double ultima_interacao_ = 0;

    // cutucada
    float irritacao_ = 0;
    int limiar_bravo_;         // cutucadas até ficar bravo (personalidade)
    float calma_por_s_;        // quanto a irritação cai por segundo (personalidade)

    // carinho
    int carinhos_ = 0;
    double janela_carinho_ = -1e9;
    bool beijinho_ = false;

    // vida própria
    double prox_vida_ = 30;
    Ociosa ociosa_ = Ociosa::Nada, ultima_ociosa_ = Ociosa::Nada;
    double ociosa_em_ = 0;
    int olhada_ = -1;
    float lado_ = 1;
    bool noite_ = false;

    // dança
    double danca_ate_ = -1;
    float danca_bpm_ = 120;
    double danca_batida_ = 0;
    double ultimo_bonus_musica_ = -1e9;

    // toque
    struct Botao {
        bool antes = false;
        double desde = 0;
        bool segurou = false;
    } toque_;
};

}  // namespace comportamento
