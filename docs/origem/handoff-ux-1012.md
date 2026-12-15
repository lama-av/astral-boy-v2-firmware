# Handoff de UX de 10/12/2026 para o firmware

- **De:** UX (dona da Bíblia), repassado pelo planejador do firmware. **Para:** agente de código do VS Code (`astral-boy-v2-firmware`).
- **Data:** 10/12/2026. **Versão base:** `2.0.0-etapa.7.5` (linha "Versão" do `HANDOFF.md`).
- **Fonte:** Bíblia do Produto, aba UX do toy, revisão 51: https://claude.ai/artifact/5tTppkA7oX84gx5czZ8Cjq#55b61e76-de3d
- **Aprovação:** todas as decisões abaixo foram tomadas pelo Raphael em 10/12. Nada aqui autoriza push; o Raphael aprova cada etapa.
- **Substitui:** `docs/origem/handoff-ux-telas-1012.md`, que tinha uma parte destas decisões e pode ser ignorado.
- **Afeta o firmware?** Agora só os docs (`docs/ux/toy.md`, `docs/ux/README.md`, `docs/FRONTEND.md`). O código entra na etapa das telas, que é o item 3 da ordem de trabalho do `handoff-contratos-1012.md`. Nada aqui mexe no motor, no sorteio nem no `SPECIES0`.

Legenda: `DECIDIDO` = vale, implementar · `PROPOSTA` = jeito sugerido, o agente pode propor outro · `EM ABERTO` = ainda sem decisão.

## Notas do planejador para quem programa

- **Detector de caminhada:** o anel do ovo (item 3) e os passos dependem de um contador de passos, que ainda não existe. Hoje o `movimento/` ignora de propósito caminhar e correr. Na dev240, simule pelo monitor serial (comando `andar on/off`) até o contador existir.
- **Negativo (item 4):** o quadro já é montado inteiro na PSRAM (etapa 7). A inversão `px ^ 0xFFFF` funciona igual com os bytes trocados do ST7789. Ela precisa rodar depois das camadas Fundo, Rosto e Efeitos e antes das sobreposições. Se as sobreposições forem desenhadas no mesmo passe por faixa, inverta a faixa antes de desenhar as sobreposições.
- **Substitui a aura:** o prêmio do 12º signo era a aura (09/12) e passa a ser o negativo.
- **Brilho automático:** depende do VCNL4040, que ainda não chegou. Até lá, o brilho fica fixo.

## Portões (o que o Raphael confere na placa, quando a etapa das telas existir)

| Item | Conferir |
| --- | --- |
| 2 | Na v2.0, deslizar para a lateral a partir do Eu volta ao Rosto, e o contrário também |
| 3 | Com `andar on`, o anel do ovo aparece sobre o rosto; com `andar off`, ele some |
| 4 | Comando `negativo`: o rosto e o fundo invertem as cores, e o relógio e o anel continuam normais; o teste dourado não muda |
| 5 | A tela Eu abre em Dados, rola pela borda até Ajustes, e só os Ajustes mudam alguma coisa |

---

## 1. Nomes das telas — DECIDIDO

| Antes | Agora | O que é |
| --- | --- | --- |
| Jornada | **Astrolábio** | Mapa dos 12 signos (a jornada de passos continua se chamando jornada) |
| Ninho (tela) | **Nebulosa** | Tela dos ovos |

- "ninho" minúsculo continua sendo a **base de carregar** (o ovo de TPU). Não renomear nada ligado à carga ("Wi-Fi do ninho", "fila do ninho").
- Como Nebulosa também é o motor de rostos (`firmware/nebulosa/`), a regra é: nos docs, sempre "tela Nebulosa" ou "motor Nebulosa". **No código, a tela não pode se chamar `nebulosa`**. PROPOSTA: `tela_ovos` e `tela_astrolabio` como identificadores; o nome "Nebulosa" aparece só em texto mostrado ao usuário.
- Afeta: `docs/ux/toy.md`, `docs/ux/README.md`, `docs/FRONTEND.md` (lista de telas), qualquer enum de telas.

## 2. Telas laterais em carrossel — DECIDIDO

Ordem: Rosto → Constelação → Astrolábio → Nebulosa → Eu → (volta ao) Rosto. O deslize lateral **dá a volta** nas pontas, nos dois sentidos. Na v2.0 o carrossel é Rosto → Constelação → Eu → Rosto.

## 3. Ovos — DECIDIDO

- **Tela Nebulosa:** ovo chocando no centro com anel de progresso; guardados numa **fileira embaixo**, até **9**. Tocar num guardado troca qual choca. Com 9 guardados, ovo novo só entra quando outro chocar.
- **Anel no rosto:** só aparece **enquanto a pessoa anda** (usar o mesmo detector de caminhada do contador de passos); parado, o rosto fica limpo.
- **Raridade:** comum, raro e lendário chocam com **1×, 3× e 6×** os passos do ovo comum daquela fase.
- **Prêmio dos signos 1 a 11:** completar cada signo dá **um ovo lendário** (além do amigo especial da estrela final, que continua).

## 4. Prêmio do 12º signo: negativo — DECIDIDO (implementação: PROPOSTA)

- Completar o 12º signo libera o **negativo**: as cores da tela invertidas. O case não muda.
- Fica liberado no aparelho, vale para **qualquer rosto ativo**, e liga/desliga em **Eu → Ajustes** (o item só aparece depois de liberado).
- Referência visual: `UX/testes/rosto-negativo-comparacao.png` (o do meio é o certo: só a tela).
- PROPOSTA de implementação: no compositor, inverter só as camadas **Fundo + Rosto + Efeitos de rosto** (`px ^ 0xFFFF` em RGB565) antes de mandar para a tela. Sobreposições (relógio, anel), telas laterais e telas cheias ficam normais, para não perder leitura. É pós-processamento: **não mexe no sorteio nem no desenho do motor**, então o teste dourado não muda.
- Guardar só um bit na NVS: `negativo_liberado` e `negativo_ligado`.
- EM ABERTO: se o LED de humor também inverte a cor; se o site mostra o rosto em negativo para quem liberou.

## 5. Tela Eu — DECIDIDO

Sem rosto (ele já aparece no Rosto e na Constelação). Fundo na **cor do DNA do bichinho ativo**. Quatro partes, roladas pela borda (componente "lista na borda"):

| Parte | Conteúdo | Muda algo? |
| --- | --- | --- |
| Dados (abre aqui) | Nome, idade em dias, fase, raridade, origem (nativo, chocado ou filho) e pais | Não |
| Diário | Marcos em ordem (nasceu, 7, 30 e 100 dias, primeiro amigo, ovos chocados, signos completos), um por tela, ícone + uma linha | Não |
| Dono | QR e código de dono; estado "registrado" ou "livre"; apelido do dono, se a pessoa quiser | Não |
| Ajustes | Volume, vibração, sensibilidade ao toque, encontros automáticos, Wi-Fi, espelho e relatório de travamento (desligados de fábrica), negativo (depois do 12º), versão, créditos, QR do projeto aberto | Sim |

Sem brilho manual (é automático pelo sensor de luz). Sem botão Liberar (só no site, ADR-005).

## 6. Correção de doc

`docs/ux/README.md`, tabela "O que mudou": a linha "Login no web app: Sem e-mail; o celular que registrou é o dono (06/12)" está velha. Vale o ADR-005 (conta com Google ou link no e-mail, 09/12). Também tirar da tabela "Decisões de UX em aberto" as linhas resolvidas aqui (raridade, limite de ovos, Ninho e anel, nomes, telas laterais, conteúdo do Eu).

## 7. Faixa dos gestos de borda — DECIDIDO (número: PROPOSTA)

Acrescentado depois, ainda em 10/12. O Raphael escolheu o case **F2**: o vidro fica 2,4 mm para dentro, e a borda do case sobe em arco até ele. O dedo que vem do case só encosta no vidro alguns milímetros para dentro, então uma faixa de borda estreita perderia os deslizes.

- Conta como **gesto de borda** o deslize que começa dentro da faixa e entra na tela.
- Largura da faixa: constante com nome, `FAIXA_BORDA_PX`. **Proposta: 40 px** na tela de 412 px, uns 3,6 mm (a tela de 1,46" tem cerca de 37 mm de diâmetro, ou seja, ~0,09 mm por pixel). Faixa aceitável: 25 a 60 px. Substitui o anel de ~20 px citado antes nos docs de UX.
- Calibrar no case impresso, junto com o teste de ruído do touch perto da borda (etapa 8).
- Portão: com o case F2, deslizar a partir do case abre o gesto de borda certo em 9 de 10 tentativas, e o carinho no meio da tela nunca dispara gesto de borda.

## Continua em aberto (não implementar ainda)

- A jornada recomeça depois do 12º signo? (proposta na Bíblia: sim, com metas fixas)
- Limite de bichinhos por aparelho (medir na placa).
- Ruído do touch perto da borda da 1.46C (etapa 8).

## Afeta quem?

- **Firmware:** itens 1 a 6.
- **Motor Nebulosa:** só o nome (item 1) e, opcional, a prévia do negativo no editor (handoff separado).
- **Web app:** nomes das telas no espelho da Constelação; item 4 em aberto.
