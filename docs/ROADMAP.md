# Roadmap do firmware

Cada etapa termina com algo visível na tela e só começa depois que o Raphael aprova a anterior. As etapas 1 a 6 rodam na protoboard dev240. Versão de cada etapa: `2.0.0-etapa.N` (ver `PROCESSO.md`; as antigas `0.N.x` valem como `2.0.0-etapa.N.x`).

## v2.0 · lançamento

- [x] **1. Projeto vazio** — tela acesa. Portão: círculo de 240 px com borda lisa e cantos pretos. *(aprovada pelo Raphael na placa em 09/12/2026: borda lisa, cores certas, imagem inteira; 10 quadros por segundo)*
- [x] **2. Renderizador** — formas, traços, transparência e recorte, com um rosto escrito à mão. Portão: rosto parado sem serrilhado, ao lado de um print do editor. *(0.2.0 entregue em 09/12/2026: o rosto padrão foi gravado do editor em vez de escrito à mão; teste no PC passou; gravada na placa, 8 quadros por segundo; aprovada pelo Raphael em 09/12/2026)*
- [x] **3. O seu bichinho** — exportador no editor (`bichinho_teste.h` + poses) e animador com molas, piscar, olhar e respiração. Portão: rosto vivo a 30 quadros por segundo, trocando de pose pelo comando `pose`. *(0.3.0 gravada na placa em 09/12/2026: 30 a 31 quadros por segundo em todas as poses, `pose` e botão BOOT funcionando; aprovada pelo Raphael em 09/12/2026)*
- [ ] **4. Comportamento** — eventos, `React()` da v1, botão BOOT e comandos seriais (o TTP223 saiu do projeto em 09/12/2026). Portão: cada comando dispara a reação certa. *(0.4.0 gravada na placa em 09/12/2026: todos os comandos seriais com a reação certa, 31 quadros por segundo; falta testar o toque de verdade. Desde a 7.5 o BOOT não faz parte do comportamento)*
- [ ] **5. Ouvidos e sons** — `astral_ears.h` e `astral_music.h` ligados direto no I2S. Portão: uma palma assusta e uma música faz dançar. *(0.5.0 gravada na placa em 09/12/2026: teste no PC passou; na placa 31 quadros por segundo e um barulho de verdade assustou; falta o Raphael testar palma e música)*
- [ ] **6. Todos os bichinhos** — antes de congelar: consertar o terceiro olho na Nebulosa e reservar os 12 DNAs dos amigos da jornada; congelar o `G1`, portar o sorteio, criar as poses tonto, dançando, comendo e faminto. Portão: teste dourado com 1.000 DNAs 100% igual. *(0.6.0 em 09/12/2026: sorteio portado e teste dourado passando, 1.003 de 1.003 iguais; na placa, `nascer` troca de bichinho. Terceiro olho fica como está (decisão do Raphael em 09/12/2026). As 4 poses foram feitas em 10/12/2026 (0.7.1, Nebulosa 0.15.0). Os 12 amigos ficam para depois e o G1 congela só no lançamento, decisões do Raphael em 10/12/2026)*
- [ ] **7. Peças novas na protoboard** — MPU6050, VCNL4040, DRV2605L e LED. *(0.7.0 em 09/12/2026, parte 1: MPU6050 com olhar, tonto, queda, batidinha e virado; teste no PC passou; na placa, depois de trocar o módulo, o sensor responde e os eixos foram calibrados; física do editor no chacoalhar, inclinação e tela sem rasgo; parte 1 aprovada pelo Raphael na placa em 09/12/2026. VCNL4040, DRV2605L e LED ainda não chegaram. Em 10/12/2026, `2.0.0-etapa.7.5`: o BOOT só faz bichinho novo (segurar 0,6 s); as interações são todas pelo toque)*
- [ ] **8. Port para a Waveshare** — pasta `ws146c`. Portão: mesmo DNA e mesma pose iguais nas duas telas; medir ruído do touch perto da borda do case. *Em andamento (2.0.0-etapa.8.1): a placa funciona, com bateria, a 23 a 30 quadros por segundo; falta o portão.*
- [ ] **9. Telas** Rosto, Constelação (grade de rostinhos e card) e Eu; relógio na borda de cima. *Em andamento (2.0.0-etapa.9.13, aprovada em 16/12/2026): as três telas e o swipe funcionam na Waveshare pelo monitor serial; swipe e toque aprovados com o dedo em 15/12/2026; reações do corpo, levantar para ver a hora e animações ociosas aprovadas em 15/12/2026; relógio e mapa da Constelação em teste; faltam o QR do dono e os ajustes de Wi-Fi e vibração.*
- [ ] **10. Encontros** por ESP-NOW e brincadeira por toque (cartas cinza). *Em andamento (2.0.0-etapa.10.3): cartão, reencontro, laço, brincadeira e encontro dormindo testados entre duas placas; faltam medir o consumo e a assinatura (C5).*
- [ ] Fila de registros e atualização pelo Wi-Fi no ninho, com USB de reserva.
- [ ] Back-end do lançamento (Worker, D1, Firebase, site), NFC NTAG213 e script de bancada.
- [ ] Segurança de produção (boot seguro, flash criptografado, chaves no eFuse) numa placa de sacrifício.

## v2.1 · jornada

- [ ] Contador de passos, jornada dos 12 signos, ovos, tela Nebulosa e troca de rosto pela coleção. *Em andamento (2.0.0-etapa.12, adiantada a pedido do Raphael em 16/12/2026): contador de passos, Astrolábio e tela Nebulosa com os cristais (antes, ovos) prontos, em teste; falta conferir andando de verdade. Faltam a estrela final com prazo, amigos e negativo. Em aberto: se o Astrolábio já sai na v2.0.*

## v2.2 · entre pessoas

- [ ] Cruzamento e troca de bichinhos (depois de testar queda de energia no meio), selos de evento com farol, espelho da Constelação e figurinhas.

## Fora da v2

- Modo rave (cortado em 09/12/2026).
