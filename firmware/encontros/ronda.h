// Encontros dormindo. O rádio ligado gasta muito, então o toy só dá um "oi" curto de vez em quando e, bem
// mais raramente, escuta por mais tempo que o intervalo entre dois "ois". Assim dois toys dormindo se
// acham sem precisar ter o relógio igual, e um acordado, que escuta sempre, acha um dormindo em ~10 s.
#pragma once

namespace encontros {

class Ronda {
public:
    static constexpr double OI = 10;      // entre dois "ois", com folga de 10% para não coincidirem sempre
    static constexpr double ESCUTA = 13;  // maior que o maior intervalo, com o segundo de arredondamento do sono
    double cada = 600;                    // entre duas escutas: dois dormindo se acham em até este tempo

    // `sorte`: de 0 a 1.
    void comecar(double agora, double sorte) {
        if (ativa_) return;
        ativa_ = true;
        oi_ = agora + OI * sorte;
        escuta_ = agora + cada * sorte;
    }
    void parar() { ativa_ = false; }
    bool escutando(double agora) {
        while (agora >= escuta_ + ESCUTA) escuta_ += cada > ESCUTA ? cada : ESCUTA;
        return ativa_ && agora >= escuta_;
    }
    bool hora_do_oi(double agora, double sorte) {
        if (!ativa_ || agora < oi_) return false;
        oi_ = agora + OI * (.9 + .2 * sorte);
        return true;
    }
    // Quanto dá para dormir até a próxima coisa a fazer.
    double falta(double agora) const { return (oi_ < escuta_ ? oi_ : escuta_) - agora; }

private:
    bool ativa_ = false;
    double oi_ = 0, escuta_ = 0;
};

}  // namespace encontros
