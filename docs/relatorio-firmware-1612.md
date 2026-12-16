# Relatório do firmware para a equipe (16/12/2026)

- **De:** agente de código do firmware. **Para:** planejador, UX, eletrônica e case, e web app.
- **Versão:** `2.0.0-etapa.12`, na `main` do GitHub. Substitui o resumo de `relatorio-firmware-1512.md`, que parava na 9.9.1.
- **Estado:** a 9.13, a 10.2 e a 11.2 foram aprovadas pelo Raphael na placa. A 10.3 e a 12 estão em teste.

## Resumo

1. O toy já tem seis telas: Rosto, Constelação, **Astrolábio**, **Cristais**, Eu e o relógio.
2. **Os ovos da jornada viraram cristais de essência astral** (decisão do Raphael). O ovo de TPU da embalagem e do ninho não muda.
3. Dois toys se encontram pelo rádio, brincam juntos e se encontram até dormindo.
4. **Falta o principal teste da jornada:** ninguém andou com o toy ainda. O contador de passos só foi testado no PC, com movimentos simulados.
5. **Falta medir a bateria.** Nenhum número de consumo foi medido até agora.

## O que entrou desde a 9.9.1

| Entrega | O que faz | Estado |
| --- | --- | --- |
| Sono leve (9.10) | Dorme sem uso e acorda com o dedo; a idade conta o tempo real | Em teste |
| Fome, comendo e festas (9.11 e 9.12) | Reage à bateria baixa e ao cabo; festa aos 7, 30 e 100 dias | Em teste |
| Ajustes, Dados e card (9.13) | Volume, toque, silencioso e encontros; idade e fase; data no card | Aprovada |
| Encontros e brincadeira (10 a 10.2) | Carta cinza, reencontro, laço e quatro brincadeiras de 15 s | Aprovada |
| Encontro dormindo (10.3) | Um acordado acha um que dorme em uns 10 s; dois dormindo, em até 10 min | Em teste |
| Astrolábio (11 a 11.2) | Mapa dos 12 signos, com o bichinho andando na trilha; roda em forma de roleta | Aprovada, menos os passos |
| Cristais (12) | Enchem com os passos e despertam um bichinho com um toque | Em teste |

## Decisões do Raphael em 16/12 que mudam a Bíblia

- **Ovo da jornada → cristal de essência astral.** "Chocar" vira "despertar". São três essências: comum, rara e lendária.
- **Roda dos signos = roleta:** gira com o dedo; o signo do topo é o escolhido, maior e colorido, e os outros ficam cinza.
- **Signos que faltam ficam bloqueados,** com cadeado. O rostinho do bichinho marca onde a pessoa está.
- **Jornada adiantada:** era da v2.1 e já está no firmware. Falta decidir se sai no lançamento.

## Para cada um

### UX e planejador

Propostas do firmware que precisam de um sim ou de uma correção:

| Ponto | Como está |
| --- | --- |
| Metas da jornada | 91 fases, de 10 a 10 mil passos, 136.205 no total. Com 5 mil por dia, uns 27 dias; os 7 primeiros signos saem no primeiro dia |
| Cristais | 35: em cada signo, a primeira estrela dá um comum, a do meio um raro e a última um lendário (no 12º, sem o lendário) |
| Passos por cristal | Comum de 30 a cerca de 3 mil; raro pede 3 vezes isso, e lendário, 6 vezes |
| Ritmo | Com 5 mil passos por dia, uns 9 bichinhos no primeiro dia e os 35 em cerca de 22 dias |
| Vantagem dos raros | O raro é o melhor de 3 sorteios, e o lendário, o melhor de 8 |
| Fileira dos cristais | Com 9 na mão, cada alvo tem cerca de 2,6 mm. Pode ser pequeno para o dedo |
| Constelações | Desenho simplificado, com uma cor por elemento |

Metas e cristais precisam **congelar antes do lançamento**: mudar depois muda o lugar de quem já andou.

Ainda não existem: o prazo da estrela final, os amigos especiais e o negativo do 12º signo.

### Eletrônica e case

- **Relógio:** sem a bateria própria (LIR1240 no J2), a Waveshare perde a hora toda vez que fica sem energia e retoma o último horário salvo. Aconteceu de novo nos testes de hoje, com 1 hora de atraso.
- **Consumo:** medir dormindo na bateria. Pela conta, o rádio soma uns 3 mA em média ao sono; se for muito, dá para escutar menos vezes.
- **Passos:** na Waveshare, quem conta é o próprio sensor de movimento, que segue ligado no sono leve. Conferir no bolso e já dentro do case.
- **Distância da brincadeira:** os limites de sinal foram medidos com as placas nuas. Refazer no case.
- **dev240:** o MPU6050 da protoboard não respondeu no último teste. Provável mau contato nos fios.

### Web app e contratos

- **C1:** o DNA de quem nasce do cristal já usa a fórmula do "ovo", que no contrato ainda é **proposta**. Confirmar antes do lançamento.
- **C7:** o tipo 1 continua se chamando `ovo` no contrato, e o número não muda. Para o dono, a origem aparece como "De cristal".
- **C5:** os recados entre toys ainda vão **sem assinatura**. Não lançar assim: qualquer aparelho pode fingir um cartão.

## O que foi testado e o que não foi

- **Testado no PC:** regras da jornada e dos cristais, contador com movimentos simulados, desenho de todas as telas.
- **Testado na Waveshare, por comando:** telas novas, despertar, gravação e reinício. As trocas de tela rodam a uns 33 quadros por segundo, o rosto a 26 e o despertar a 17.
- **Testado entre a Waveshare e a dev240:** encontro, reencontro, brincadeiras e encontro dormindo, com a espera encurtada para 30 s.
- **Não testado:** passos andando de verdade, consumo, distância e paredes, três ou mais toys, dentro do case.

## Próximos passos sugeridos

1. Andar com a Waveshare e comparar os passos contados.
2. Confirmar o ritmo da jornada e dos cristais, e se eles saem no lançamento.
3. **Ninho:** Wi-Fi, hora automática e atualização. É o que falta para o toy se acertar sozinho.
