// Som na placa (etapa 5): uma tarefa escuta o microfone (ouvidos) e outra toca os sons no
// alto-falante (sintetizador). As duas rodam no segundo núcleo do chip, longe do desenho.
// Só usa placa.h: funciona em qualquer placa.
#pragma once
#include "ouvidos.h"
#include "sons.h"

namespace audio {

// Um aviso dos ouvidos, para o laço principal passar ao comportamento.
struct Ouvido {
    ouvidos::Ouviu tipo;
    float bpm;      // andamento da música
    double batida;  // instante de uma batida, no relógio agora()
};

// Liga as duas tarefas. `aviso` recebe as mensagens dos ouvidos (para o monitor serial).
void iniciar(ouvidos::Ouvidos::Aviso aviso);

// Relógio comum (segundos desde que a placa ligou): o laço principal e os ouvidos usam o mesmo.
double agora();

// Pede um som (o que estava tocando para).
void tocar(sons::Som s);
// O alto-falante está tocando (ou acabou de tocar: a fila ainda está saindo).
void calar();  // para o som que estiver tocando
bool tocando();
// Volume geral: 1 = o mais alto sem distorcer.
void volume(float v);

// Próximo aviso dos ouvidos. Devolve false se não tem nenhum.
bool proximo(Ouvido& o);

// A cada 10 s, os ouvidos mandam os números para calibrar.
void falar_numeros(bool sim);
bool falando_numeros();

// Teste: toca a música da dança e deixa os ouvidos escutarem o próprio som (normalmente ele
// ignora a própria voz). Serve para conferir microfone e alto-falante juntos.
void testar_ouvidos();

}  // namespace audio
