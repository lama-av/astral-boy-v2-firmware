// Teste do comportamento no PC (etapa 4): aperta os "botões" de mentira, quadro a quadro
// (30 por segundo), e confere se cada gesto ou evento dá a reação certa no rosto.
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>

#include "animador.h"
#include "bichinho_teste.h"
#include "comportamento.h"

namespace {

using comportamento::Comportamento;
using comportamento::Evento;

const nebulosa::Bichinho& B = bichinho_teste::BICHINHO;
bool mostrar_avisos = true;
void avisar(const char* t) {
    if (mostrar_avisos) std::printf("      [bicho] %s\n", t);
}

// Um bichinho novo, com relógio próprio.
struct Mundo {
    nebulosa::Animador anim{B, 99};
    Comportamento c{anim, B, avisar, 5};
    double agora = 0;
    bool toque = false;
    // anda `seg` segundos com os botões como estão
    void anda(double seg) {
        const int n = int(std::lround(seg * 30));
        for (int i = 0; i < n; i++) {
            agora += 1.0 / 30;
            c.entradas(toque, agora);
            c.passo(agora);
            anim.passo(1.f / 30);
        }
    }
    void toca(double seg) {  // encosta por `seg` e solta
        toque = true;
        anda(seg);
        toque = false;
        anda(1.0 / 30);
    }
    std::string rosto() const { return B.poses[anim.pose()].id; }
};

int falhas = 0;
void confere(bool ok, const char* o_que, const std::string& detalhe = "") {
    std::printf("  %-6s %s%s%s\n", ok ? "OK" : "FALHOU", o_que, detalhe.empty() ? "" : "  -> ", detalhe.c_str());
    if (!ok) falhas++;
}

}  // namespace

int main() {
    std::printf("comportamento (bichinho %s; poses: neutro, feliz, assustado, sono, curioso, bravo, carinho, saudade, astral)\n",
                B.codigo);

    {
        std::printf("ligou\n");
        Mundo m;
        m.anda(1);
        confere(m.rosto() == "neutro", "comeca neutro", m.rosto());
        confere(std::fabs(m.c.humor() - 80) < .1f, "humor comeca em 80 (v1)");
    }
    {
        std::printf("cutucadas (docs/ux/toy.md)\n");
        Mundo m;
        m.anda(1);
        m.toca(.1);
        confere(m.rosto() == "curioso", "1a cutucada: surpresa (curioso)", m.rosto());
        m.anda(.5);
        m.toca(.1);
        confere(m.rosto() == "curioso", "2a cutucada: fecha o olho, sem trocar a pose", m.rosto());
        m.anda(.5);
        m.toca(.1);
        m.anda(.5);
        m.toca(.1);
        confere(m.rosto() == "bravo", "4a cutucada: bravo", m.rosto());
        for (int i = 0; i < 3; i++) {
            m.anda(.4);
            m.toca(.1);
        }
        confere(m.rosto() == "bravo" && m.c.irritacao() >= 7, "continuando: emburra (bravo, vira o rosto)");
        m.anda(15);
        confere(m.rosto() == "neutro", "parou de cutucar: volta ao neutro", m.rosto());
        m.anda(15);
        confere(m.c.irritacao() < .01f, "a irritacao passa", std::to_string(m.c.irritacao()));
    }
    {
        std::printf("carinho (v1 Cuddle)\n");
        Mundo m;
        m.anda(1);
        m.toca(.8);
        confere(m.rosto() == "feliz" || m.rosto() == "carinho", "segurar o toque = carinho", m.rosto());
        confere(m.c.humor() > 85, "carinho sobe o humor", std::to_string(m.c.humor()));
        m.toque = true;
        m.anda(4);
        confere(m.rosto() == "carinho", "segurando mais: ronronando (carinho)", m.rosto());
        m.toque = false;
        m.anda(6);
        confere(m.rosto() == "feliz", "depois: feliz (humor alto)", m.rosto());
        for (int i = 0; i < 3; i++) {  // já foram 2 (o toque e o segurar mais); este é o 3o, 4o e 5o
            m.anda(2);
            m.toca(.8);
        }
        confere(m.rosto() == "bravo", "5 carinhos em 40 s: 'chega!' (bravo)", m.rosto());
    }
    {
        std::printf("pazes (v1)\n");
        Mundo m;
        m.anda(1);
        for (int i = 0; i < 25; i++) {  // cutuca muito até ficar bolado
            m.toca(.1);
            m.anda(.3);
        }
        confere(m.c.humor() < 40, "cutucar demais baixa o humor", std::to_string(m.c.humor()));
        m.anda(20);
        m.c.evento(Evento::Carinho, m.agora);
        confere(m.c.irritacao() == 0, "carinho apaga a irritacao");
    }
    {
        // O BOOT saiu do comportamento: na dev240 ele só faz nascer um bichinho novo (main.cpp).
        // Chamado e tonto continuam como eventos (comandos `chamar` e `tonto`, e sacudir).
        std::printf("chamado e tonto (sem o BOOT)\n");
        Mundo m;
        m.anda(1);
        m.c.evento(Evento::Chamado, m.agora);
        m.anda(.1);
        confere(m.rosto() == "feliz", "chamado: olha e sorri", m.rosto());
        m.anda(4);
        m.c.evento(Evento::Tonto, m.agora);
        m.anda(.1);
        confere(m.rosto() == "tonto", "tonto", m.rosto());
    }
    {
        std::printf("barulho (v1)\n");
        Mundo m;
        m.anda(1);
        m.c.evento(Evento::Barulho, m.agora);
        m.anda(.1);
        confere(m.rosto() == "assustado", "barulho: susto", m.rosto());
        m.anda(4);
        confere(m.rosto() == "neutro", "depois de 3 s volta", m.rosto());
    }
    {
        std::printf("saudade (v1 CheckLonely)\n");
        Mundo m;
        mostrar_avisos = false;  // a vida própria fala muito em 3 h
        m.anda(Comportamento::SOZINHO_ATE_SAUDADE - 60);
        confere(!m.c.com_saudade(), "quase 3 h: ainda sem saudade");
        mostrar_avisos = true;
        m.anda(120);
        confere(m.c.com_saudade() && m.rosto() == "saudade", "3 h sem ninguem: saudade", m.rosto());
        m.toca(.8);
        confere(!m.c.com_saudade() && m.rosto() == "carinho", "carinho: 'voce voltou!' (carinho)", m.rosto());
    }
    {
        std::printf("animacoes ociosas\n");
        Mundo m;
        m.c.ao_tocar([](sons::Som) { falhas++; });  // nenhuma toca som
        mostrar_avisos = false;
        int vezes = 0, repetidas = 0, tipos[4] = {}, menos = 99;
        double em = 0;
        auto antes = Comportamento::Ociosa::Nada;
        std::string rosto = m.rosto();
        for (int bloco = 0; bloco < 4; bloco++) {  // 4 vezes 5 min
            int aqui = 0;
            for (int i = 0; i < 30 * 300; i++) {
                m.anda(1.0 / 30);
                const std::string novo = m.rosto();
                if (novo != rosto && novo != "neutro") {
                    const auto o = m.c.ultima_ociosa();
                    repetidas += o == antes;
                    antes = o;
                    tipos[int(o)]++;
                    aqui++;
                    em = m.agora;
                }
                rosto = novo;
            }
            vezes += aqui;
            menos = aqui < menos ? aqui : menos;
        }
        mostrar_avisos = true;
        confere(menos >= 5 && em > 0, "5 min parado: pelo menos 5 ociosas", "no pior de 4, " + std::to_string(menos));
        confere(repetidas == 0, "nunca a mesma duas vezes seguidas", std::to_string(vezes) + " ociosas");
        confere(tipos[1] && tipos[2] && tipos[3], "as tres aparecem",
                std::to_string(tipos[1]) + " olhar, " + std::to_string(tipos[2]) + " bocejo, " + std::to_string(tipos[3]) + " cantarolar");
        while (m.c.ultima_ociosa() != Comportamento::Ociosa::Cantarolar) m.c.ociosa(m.agora);
        m.anda(1);
        confere(m.anim.dancando() && m.rosto() == "feliz", "cantarolar: balanca com a cara feliz", m.rosto());
        m.toca(.1);
        m.anda(.5);
        confere(!m.anim.dancando() && m.rosto() == "curioso", "cutucou: para de cantarolar e reage", m.rosto());
    }
    {
        std::printf("fome e energia\n");
        Mundo m;
        const bool tem = m.anim.achar_pose("faminto") >= 0 && m.anim.achar_pose("comendo") >= 0;
        const char *fome = tem ? "faminto" : "saudade", *come = tem ? "comendo" : "feliz";
        m.anda(1);
        const float humor = m.c.humor();
        m.c.fome(true);
        m.anda(1);
        confere(m.rosto() == fome, "bateria baixa: cara de fome", m.rosto());
        m.toca(1);
        confere(m.rosto() != fome, "com fome, ainda reage ao carinho", m.rosto());
        m.anda(6);
        confere(m.rosto() == fome && m.c.humor() >= humor, "volta para a fome, sem perder humor", m.rosto());
        m.c.evento(Evento::Plugou, m.agora);
        m.anda(2);
        confere(m.rosto() == come && !m.c.com_fome(), "ligou na energia: come", m.rosto());
        m.anda(Comportamento::COMENDO);
        confere(m.rosto() != come || !tem, "acabou de comer", m.rosto());
    }
    {
        std::printf("marco\n");
        Mundo m;
        m.anda(1);
        m.c.evento(Evento::Marco, m.agora);
        m.anda(1);
        confere(m.rosto() == "feliz" && m.anim.dancando(), "marco: festa, feliz e balancando", m.rosto());
        m.anda(Comportamento::FESTA);
        confere(!m.anim.dancando(), "a festa acaba", m.rosto());
    }
    {
        std::printf("pose fixa (comando pose)\n");
        Mundo m;
        m.anda(1);
        m.c.fixar_pose(m.anim.achar_pose("sono"));
        m.toca(.1);
        m.anda(1);
        confere(m.rosto() == "sono", "pose fixa nao muda com cutucada", m.rosto());
        m.c.fixar_pose(-1);
        m.anda(3);
        confere(m.rosto() == "neutro", "pose auto: volta ao comportamento", m.rosto());
    }
    std::printf("RESULTADO: %s\n", falhas ? "FALHOU" : "PASSOU");
    return falhas ? 1 : 0;
}
