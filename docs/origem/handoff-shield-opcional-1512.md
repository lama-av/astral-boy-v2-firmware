# Handoff de 15/12/2026 para o firmware: um binário para a versão simples e a deluxe

- **De:** planejador do firmware, repassando uma direção da Eletrônica. **Para:** agente de código do VS Code.
- **Data:** 15/12/2026. **Versão base:** `2.0.0-etapa.8.4`.
- **Status:** a direção ainda está **em estudo** pelo Raphael: lançar uma versão simples, sem shield, e depois uma deluxe, com shield. Mesmo assim, detectar os periféricos é barato, não atrapalha se a decisão mudar e deixa o firmware mais robusto. Por isso vale fazer já.
- **Afeta o firmware?** Sim: a inicialização da placa `ws146c` e as reações que dependem de luz, proximidade, háptico e LED. Não mexe no motor nem nos contratos.

Legenda: `DECIDIDO` = implementar · `PROPOSTA` = constante com nome, fácil de trocar · `EM ABERTO` = não implementar ainda.

## 1. Detectar o shield ao ligar — DECIDIDO

- O mesmo binário serve as duas versões.
- Ao ligar, procure no barramento I2C do J9 (GPIO 10/11):
  - **VCNL4040** em `0x60`;
  - **DRV2605L** em `0x5A`.
- Não confie só no endereço responder. Confira a identidade de cada chip:
  - **VCNL4040:** o registrador de ID (`0x0C`) lê `0x0186`;
  - **DRV2605L:** no registrador `0x00`, os bits 7:5 valem `7`.
- Achou: ativa proximidade/luz e háptico. Não achou: segue sem eles, sem erro, sem travar e sem atrasar o boot mais que ~50 ms.
- Cada periférico é independente. Achar só um dos dois funciona.
- **Comando novo:** `perifericos` mostra o que foi achado. Também vale mostrar em Eu → Ajustes → versão.
- **Barramento compartilhado (confirmado pela Eletrônica em 15/12):** o J9 é extensão do mesmo I2C dos chips da placa (SCL GPIO 10, SDA GPIO 11), com os pull-ups da Waveshare. Use o driver I2C que já existe para o QMI8658, o PCF85063 e o touch. **Não** crie um segundo barramento nos mesmos pinos.
- **Endereços:** PCF85063 = `0x51`, QMI8658 = `0x6A`/`0x6B`, expansor de I/O = `0x20`–`0x27`. O touch ainda não foi conferido no esquemático, mas o firmware já fala com ele: confirme qual é. Nenhum dos conhecidos bate com `0x60` ou `0x5A`.
- **Pedido:** o comando `perifericos` também lista **todos** os endereços que responderam no barramento. Mande essa lista no `HANDOFF.md`, para a Eletrônica fechar o mapa de endereços.

## 2. LED SK6812 — DECIDIDO (com um cuidado)

O SK6812 só recebe dados, não responde, então **não dá para detectá-lo** como os chips I2C.

**Proposta:** o LED liga só se o shield foi achado, ou seja, se o VCNL4040 ou o DRV2605L respondeu. Sem shield, o GPIO 12 fica parado em nível baixo.

Se um dia existir shield sem esses chips, a bancada grava uma marca na NVS (`tem_led`).

## 3. Sem shield, as reações usam só toque, IMU e microfone — DECIDIDO

| O que depende do shield | Sem shield |
|---|---|
| Brilho automático (sensor de luz) | Brilho fixo (PROPOSTA: 70%, faixa 50–90%). Ver o ponto 4 |
| Escuro = sonolento / "modo chaveiro no escuro, nada dispara" | Não existe. Valem a tela virada para baixo (apaga) e o tempo sem toque |
| Proximidade (mão perto, encostar em outro toy) | Não existe. O encontro por rádio continua |
| Vibração (tonto, carinho, cutucada) | Sem vibração. O som e o rosto carregam a reação |
| LED de humor | Apagado |

## 4. Para a UX decidir — EM ABERTO

- **Brilho na versão simples:** a UX tirou o brilho manual porque ele seria automático pelo sensor. Sem o sensor, sobram três caminhos:
  - brilho fixo;
  - escurecer à noite pelo relógio;
  - voltar o brilho manual só quando não há sensor.
- **"Modo chaveiro no escuro":** sem sensor de luz, quem apaga a tela é o tempo sem toque. Qual é esse tempo?

## Portões

| Conferir | Como |
|---|---|
| Sem shield | A Waveshare sozinha liga normal, `perifericos` diz "nenhum", e nada trava nem dá erro |
| Com shield (quando existir) | `perifericos` lista VCNL4040 e DRV2605L; tampar o sensor muda a luz lida; uma cutucada vibra |
| Boot | O tempo para o rosto aparecer não sobe mais que 50 ms com o scan |
