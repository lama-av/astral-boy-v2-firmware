# Handoff para o firmware: idade em tempo real (revisão de 16/12/2026)

- **De:** planejador do firmware. **Para:** agente de código do VS Code.
- **Data:** 15/12/2026, **revisto em 16/12/2026**. **Versão base:** `2.0.0-etapa.8.4`.
- **Decisão do Raphael (15/12, 21:00):** o toy vai ter **bateria de backup do relógio** (uma LIR1240 no conector J2 da Waveshare, ligada ao PCF85063). Com isso, o relógio continua contando com o toy desligado. **A idade passa a contar o tempo real**, desligado inclusive.
- **Substitui** a primeira versão deste documento (15/12), em que o bichinho só envelhecia ligado ou em repouso e a contagem era gravada a cada hora.
- **Afeta o firmware?** Sim: relógio, idade e marcos do Diário, e o caminho de bateria baixa. Não mexe no motor nem nos contratos C1/C7.

Legenda: `DECIDIDO` = implementar · `PROPOSTA` = constante com nome, fácil de trocar · `EM ABERTO` = não implementar ainda.

## 1. Um relógio só: o PCF85063 — DECIDIDO

- A hora do toy vem do **PCF85063**, que com a pilha de backup não para mais. Ele guarda segundos Unix em UTC.
- **Idade de qualquer bichinho = agora − `data` do registro C7.** O campo `data` já guarda o nascimento em segundos Unix. Não precisa de tabela extra nem de contador de vida: a seção 4 da versão anterior deixa de existir.
- O marco de 100 dias e os marcos do Diário (7, 30 e 100 dias) usam essa idade.
- A hora real chega de duas formas:
  - pelo Wi-Fi no ninho (NTP), quando ele conectar;
  - antes disso, pela hora de fábrica gravada pela bancada.

## 2. Se o relógio perder a hora — DECIDIDO

Pode acontecer se a pilha de backup acabar ou for desligada, e o toy ficar sem a bateria principal ao mesmo tempo.

- Ao ligar, confira o **flag OS (oscillator stop)** do PCF85063. Ligado = a hora não vale.
- **Guarde na NVS o "último horário conhecido"** a cada hora (PROPOSTA: `GRAVA_HORA_S = 3600`, faixa 900 a 3600 s). Guarde também ao desligar pelo PWR e ao chegar nos 5% de bateria.
- Se o flag OS estiver ligado:
  1. acerte o PCF85063 com o último horário conhecido;
  2. zere o flag;
  3. siga normalmente.

  O tempo em que ficou sem energia nenhuma se perde. Nesse caso raro, o bichinho só "dormiu" e não envelheceu, como na regra antiga.
- **A hora nunca volta para trás.** Se a hora lida for menor que o último horário conhecido, use o último horário conhecido. Assim nenhum bichinho fica mais novo.
- **Pulo para a frente pelo NTP é aceito.** Esse pulo é tempo real que passou.

## 3. Bateria em 5% — DECIDIDO

- Ao chegar nos **5%** (PROPOSTA, faixa 3 a 8%), grave o último horário conhecido e entre em **sono profundo**. A regra continua na Bíblia, conferida com a UX em 16/12.
- Acorda ao ligar o carregador ou ao apertar o PWR.
- A idade já não depende disso, porque o relógio conta com a pilha. O sono profundo serve para o toy acordar sozinho no carregador.

## 4. Versões sem a pilha — DECIDIDO

- **dev240 (protoboard):** não tem PCF85063. Use o horário do sistema, guarde o último horário conhecido na NVS e recupere ao ligar. O tempo desligado se perde, o que vale só para bancada.
- **Placa sem pilha** (por exemplo, a pilha ainda não instalada): cai no item 2 sempre que a bateria principal for desconectada.

## Portões

| Conferir | Como |
|---|---|
| Envelhece desligado | Comando `idade` mostra a idade do bichinho ativo. Desligar 10 min e religar: a idade subiu ~10 min (±2 s) |
| Hora perdida | Na bancada, tirar as duas baterias e religar: o toy volta ao último horário conhecido, avisa no monitor e não trava |
| Não volta no tempo | Comando de teste que atrasa o PCF em 1 dia: a idade não diminui |
| 5% | Simular bateria em 5% (comando de teste): grava e entra em sono profundo; ligar o carregador acorda, com a idade certa |
