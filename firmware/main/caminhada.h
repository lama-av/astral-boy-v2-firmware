// Os passos da jornada na placa: junta os do sensor (ou os contados por programa) com o total
// guardado na flash. Nada avisa a pessoa; o total só aparece quando ela olha.
#pragma once
#include <cstdint>

namespace caminhada {

void iniciar();
uint32_t total();
// Chamar de vez em quando, com a tela acesa ou apagada. true = andou desde a última vez.
bool passo(double agora);
void guardar();  // antes de dormir fundo ou desligar
void somar(int passos);  // teste: negativo também vale
void relatar();

}  // namespace caminhada
